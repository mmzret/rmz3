#include "entity.h"
#include "game.h"
#include "game/play.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "messages.h"
#include "msg_window.h"
#include "player.h"
#include "progress.h"
#include "solid.h"
#include "stagerun.h"
#include "vm.h"
#include "world.h"

static const HitboxDef sMainNPCCielHitboxDefs[2];
static const HitboxDef sMainNPCCerveauHitboxDefs[2];
static const HitboxDef sMainNPCWideHitboxDefs[2];

static void MainNPC_Init(Solid* p);
static void MainNPC_Update(Solid* p);
static void MainNPC_Die(Solid* p);

// Entity.work[0]
enum {
  NPC_NONE = 0,          // 何もせずすぐに消える
  NPC_CIEL,              // シエル
  NPC_CERVEAU,           // セルヴォ
  NPC_COLBOR,            // 道をふさぐコルボー (初めてセルヴォの部屋に行くまで)
  NPC_SEARCH_CONSOLE,    // 海底図書館の検索端末
  NPC_MAINTENANCE_ROOM,  // 『メンテナンス・ルーム 使用中…』と表示する (ミサイル後から LATER4 まで)
};

const SolidRoutine gMainNPCRoutine = {
    [ENTITY_INIT] = MainNPC_Init,
    [ENTITY_UPDATE] = MainNPC_Update,
    [ENTITY_DIE] = MainNPC_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void MainNPC_InitCommon(Solid* p);

static void MainNPC_Init(Solid* p) {
  static const SolidFunc sMainNPCInits[] = {
      MainNPC_InitCommon,
      MainNPC_InitCommon,
      MainNPC_InitCommon,
      MainNPC_InitCommon,
      MainNPC_InitCommon,
      MainNPC_InitCommon,
  };
  (sMainNPCInits[p->work[0]])(p);
}

static void MainNPC_UpdateNone(Solid* p);
static void MainNPC_UpdateCiel(Solid* p);
static void MainNPC_UpdateCerveau(Solid* p);
static void MainNPC_UpdateColbor(Solid* p);
static void MainNPC_UpdateSearchConsole(Solid* p);
static void MainNPC_UpdateMaintenanceRoom(Solid* p);

static void MainNPC_Update(Solid* p) {
  static const SolidFunc sMainNPCUpdates[] = {
      [NPC_NONE] = MainNPC_UpdateNone,
      [NPC_CIEL] = MainNPC_UpdateCiel,
      [NPC_CERVEAU] = MainNPC_UpdateCerveau,
      [NPC_COLBOR] = MainNPC_UpdateColbor,
      [NPC_SEARCH_CONSOLE] = MainNPC_UpdateSearchConsole,
      [NPC_MAINTENANCE_ROOM] = MainNPC_UpdateMaintenanceRoom,
  };
  (sMainNPCUpdates[p->work[0]])(p);
}

static void MainNPC_DieCommon(Solid* p);

void MainNPC_Die(Solid* p) {
  static const SolidFunc sMainNPCDies[] = {
      MainNPC_DieCommon,
      MainNPC_DieCommon,
      MainNPC_DieCommon,
      MainNPC_DieCommon,
      MainNPC_DieCommon,
      MainNPC_DieCommon,
  };
  (sMainNPCDies[p->work[0]])(p);
}

static void MainNPC_InitCommon(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  MainNPC_Update(p);
}

static void MainNPC_UpdateNone(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_DIE);
  MainNPC_Die(p);
}

static void MainNPC_DieCommon(Solid* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// gWorld.state の指示で立ち位置と向きを変え, 話しかけるとストーリーの進み具合に応じた会話のイベントを始める
static void MainNPC_UpdateCiel(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
      SET_FACING(p, TRUE);
      UNK_COORD(p)->x = p->pos.x;
      if (gWorld.state[0] != 0) {
        p->pos.x -= PIXEL(24);
      }
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      INIT_BODY(p, sMainNPCCielHitboxDefs, 0, NULL);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((MOTION_VALUE(p) != MOTION(CM194_CIEL, 0)) && ((gWorld.state[1] & 0x7F) == 0)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
      } else if ((MOTION_VALUE(p) != MOTION(CM194_CIEL, 6)) && ((gWorld.state[1] & 0x7F) == 1)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 6));
      } else if ((MOTION_VALUE(p) != MOTION(CM194_CIEL, 1)) && ((gWorld.state[1] & 0x7F) == 2)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 1));
      }
      SET_FACING(p, !(gWorld.state[1] & 0x80));
      if (gWorld.state[0] == 0) {
        if (UNK_COORD(p)->x != p->pos.x) {
          SetSpriteAnimation(p, MOTION(CM194_CIEL, 14));
          p->mode[1] = 3;
          break;
        }
      } else {
        if (UNK_COORD(p)->x == p->pos.x) {
          Hitbox_SetDefs(&p->body, sMainNPCWideHitboxDefs);
          SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
          p->work[2] = 8;
          p->mode[1] = 9;
          break;
        }
      }
      if (((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
        if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_19)) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_19);
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 13, 0));
        } else if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_17)) {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 11, 0));
        } else if (FLAG(gRunProgress.progress.flags, FLAG_13) && !FLAG(gRunProgress.progress.flags, FLAG_14)) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_14);
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 10, 0));
        } else if (FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_13)) {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 9, 0));
        } else if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE)) {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 8, 0));
        } else if (!FLAG(gRunProgress.progress.flags, FLAG_8)) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_8);
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 4, 0));
        } else if (FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD) && !FLAG(gRunProgress.progress.flags, FLAG_10)) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_10);
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 5, 0));
        } else {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 2, 0));
        }
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 6));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if ((gWorld.state[0] != 0) && (UNK_COORD(p)->x == p->pos.x)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
        p->work[2] = 8;
        p->mode[1] = 4;
        break;
      }
      if (gGameState.mode[2] != 0) {
        break;
      }
      gInChat = FALSE;
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
      p->mode[1] = 1;
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x += 0x8B;
      if (UNK_COORD(p)->x <= p->pos.x) {
        p->pos.x = UNK_COORD(p)->x;
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
        p->mode[1] = 1;
      }
      break;
    }
    case 4:
    case 9: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_FACING(p, FALSE);
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 5:
    case 10: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 14));
        p->mode[1]++;
      }
      break;
    }
    case 6:
    case 11: {
      UpdateSpriteAnimation(p);
      p->pos.x -= 0x8B;
      if (UNK_COORD(p)->x - PIXEL(24) >= p->pos.x) {
        p->pos.x = UNK_COORD(p)->x - PIXEL(24);
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 7:
    case 12: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_FACING(p, TRUE);
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 8:
    case 13: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 6));
        if (p->mode[1] == 8) {
          p->mode[1] = 2;
        } else {
          p->mode[1]++;
        }
      }
      break;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 話しかけると, 最初の1回はリコイルロッドとシールドブーメランを渡し, それ以降はセルヴォとの会話画面を開く
static void MainNPC_UpdateCerveau(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_BRAIN_CONTROL)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        break;
      }
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SET_FACING(p, TRUE);
      INIT_BODY(p, sMainNPCCerveauHitboxDefs, 0, NULL);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
        SET_FACING(p, FALSE);
        if (!FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD)) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD);
          MsgWin_ShowMessage(MSG_RBASE(7));  // おお！ ゼロ！ 無事だったか！！…
          VM_SetScriptWithEntity(&gStageRun.vm, gStageScriptList[ST_BASE][5], (Entity*)p);
          p->mode[1] = 3;
        } else {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 3, 0));
          p->mode[1]++;
        }
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (gGameState.mode[2] != 0) {
        return;
      }
      gInChat = FALSE;
      SET_FACING(p, TRUE);
      p->mode[1] = 1;
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IS_MSG_OPEN()) {
        return;
      }
      (&ZERO_B4(pZero2)->status)->unlockedWeapon |= (1 << WEAPON_ROD);
      (&ZERO_B4(pZero2)->status)->unlockedWeapon |= (1 << WEAPON_SHIELD);
      (&gGameState.save.status)->unlockedWeapon |= (1 << WEAPON_ROD);
      (&gGameState.save.status)->unlockedWeapon |= (1 << WEAPON_SHIELD);
      SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 1));
      p->work[2] = 8;
      p->mode[1]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 2));
        p->work[2] = 30;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 1));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 0));
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        SET_FACING(p, TRUE);
        p->mode[1] = 1;
      }
      break;
    }
  }
}

static void MainNPC_UpdateColbor(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        break;
      }
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SET_FACING(p, FALSE);
      SetSpriteAnimation(p, MOTION(OM130_PROLOGUE_RESISTANCE, 0));
      INIT_BODY(p, sMainNPCWideHitboxDefs, 64, NULL);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
        SET_FACING(p, pZero2->pos.x - p->pos.x > 0);
        MsgWin_ShowMessage(MSG_RBASE(6));  // セルヴォのへやですか？…
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IS_MSG_OPEN()) {
        return;
      }
      gInChat = FALSE;
      p->mode[1] = 1;
      break;
    }
  }
}

static const HitboxDef sMainNPCCielHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(32), PIXEL(0), PIXEL(16), PIXEL(1)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static const HitboxDef sMainNPCCerveauHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(32), PIXEL(0), PIXEL(16), PIXEL(1)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static const HitboxDef sMainNPCWideHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(80), PIXEL(1)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static const HitboxDef sMainNPCConsoleHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(1)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     role : ROLE_CHAT,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static void MainNPC_UpdateSearchConsole(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->flags |= FLIPABLE;
      INIT_BODY(p, sMainNPCConsoleHitboxDefs, 64, NULL);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
        PlaySound(SE_ARCADIA_RINGTONE);
        SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 7, 0));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (gGameState.mode[2] != 0) {
        return;
      }
      gInChat = FALSE;
      p->mode[1] = 1;
      break;
    }
    default: {
      break;
    }
  }
}

static void MainNPC_UpdateMaintenanceRoom(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) || !FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        break;
      }
      p->flags |= FLIPABLE;
      INIT_BODY(p, sMainNPCConsoleHitboxDefs, 64, NULL);
      p->pos.x += PIXEL(8);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
        MsgWin_ShowMessage(MSG_RBASE(51));  // メンテナンス・ルーム 使用中…
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (IS_MSG_OPEN()) {
        return;
      }
      gInChat = FALSE;
      p->mode[1] = 1;
      break;
    }
    default: {
      break;
    }
  }
}
