#include "enemy.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/minigame.h"
#include "world.h"

// ミニゲームで操作するハルピュイア
// see src/game/minigame/harpuia.c

// ハルピュイアの動き (mode[1]), HarpuiaMini_Update の 2 つの関数表の添字
enum HarpuiaMiniMode {
  HARPUIA_MINI_READY,     // 始まる前の待ち
  HARPUIA_MINI_RUN,       // 走っている, B ボタンで攻撃に移る
  HARPUIA_MINI_MODE2,     // このファイルからは移る所が無い
  HARPUIA_MINI_ATTACK,    // 斬る, 途中でもう一度 B ボタンを押すと 2 段目を斬る
  HARPUIA_MINI_DEFEATED,  // 残機が尽きて落ちていく
};

Enemy* CreateHarpuiaMinigameAztecFalcon(Player* p, Coords32* c, u8 n);

static const HitboxDef sHarpuiaMiniHitboxDefs[7];

static void HarpuiaMini_Init(Player*);
static void HarpuiaMini_Update(Player*);
static void HarpuiaMini_Die(Player*);

const PlayerRoutine gHarpuiaMiniRoutine = {
    [ENTITY_INIT] = (void*)HarpuiaMini_Init,
    [ENTITY_UPDATE] = (void*)HarpuiaMini_Update,
    [ENTITY_DIE] = (void*)HarpuiaMini_Die,
    [ENTITY_DISAPPEAR] = (void*)RemovePlayer,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreatePlayerHarpuia(void* q, Coords32* c, u8 n) {
  Entity* p = Player_Alloc();
  if (p != NULL) {
    p->renderPrio = 16;
    INIT_PLAYER_ROUTINE(p, PLAYER_MINIGAME_HARPUIA);
    p->pos = *c;
    p->work[0] = n;
    p->owner = q;
  }
  return p;
}

static void HarpuiaMini_Init(Player* p) {
  Coords32 c;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, TRUE);
  INIT_BODY(p, &sHarpuiaMiniHitboxDefs[0], 32, NULL);
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
  SET_PLAYER_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;

  c = p->pos;
  (p->mg).harpuia.falcon = CreateHarpuiaMinigameAztecFalcon(p, &c, 0);
  (p->mg).harpuia.unk_a = 0;
  (p->mg).harpuia.homeX = p->pos.x;
  (p->mg).harpuia.groundY = p->pos.y;
  (p->mg).harpuia.airborne = FALSE;
  (p->mg).harpuia.rising = FALSE;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
  (p->mg).harpuia.exitTimer = 0;

  HarpuiaMini_Update(p);
}

static bool32 HarpuiaMini_Mode0Input(Player*);
static bool32 HarpuiaMini_Mode1Input(Player*);
static bool32 HarpuiaMini_Mode2Input(Player*);
static bool32 HarpuiaMini_Mode3Input(Player*);
static bool32 HarpuiaMini_Mode4Input(Player*);

static void HarpuiaMini_Mode0(Player*);
static void HarpuiaMini_Mode1(Player*);
static void HarpuiaMini_Mode2(Player*);
static void HarpuiaMini_Mode3(Player*);
static void HarpuiaMini_Mode4(Player*);

static void HarpuiaMini_Move(Player*);

#define STATE ((HarpuiaMinigameState*)p->owner)

// スクロールに合わせて進み, 押し戻されてもいつもの位置へ戻る, 画面の左の外へ押し出されるか下へ落ちると残機に関係なくゲームオーバー
static void HarpuiaMini_Update(Player* p) {
  static const PlayerBoolFunc sHarpuiaMiniUpdates1[5] = {
      HarpuiaMini_Mode0Input,
      HarpuiaMini_Mode1Input,
      HarpuiaMini_Mode2Input,
      HarpuiaMini_Mode3Input,
      HarpuiaMini_Mode4Input,
  };
  static const PlayerFunc sHarpuiaMiniUpdates2[5] = {
      HarpuiaMini_Mode0,
      HarpuiaMini_Mode1,
      HarpuiaMini_Mode2,
      HarpuiaMini_Mode3,
      HarpuiaMini_Mode4,
  };

  HarpuiaMinigameState* s = (HarpuiaMinigameState*)p->owner;

  if (s->phase != 2) {
    p->pos.x += s->scrollSpeed;
    if (p->pos.x != (p->mg).harpuia.homeX + s->scrollX) {
      s32 x = p->pos.x - PIXEL(8);
      p->pos.x += Q8_MUL_FLOOR(((p->mg).harpuia.homeX + s->scrollX) - x, Q8(0.05));
      if (p->pos.x >= (p->mg).harpuia.homeX + s->scrollX) {
        p->pos.x = (p->mg).harpuia.homeX + s->scrollX;
      }
    }
  }

  if (p->pos.x < (p->mg).harpuia.homeX + STATE->scrollX - PIXEL(100)) {
    PlaySound(SE_HARPUIA_DAMAGE);
    PlaySound(SE_NOT_ALLOWED);
    STATE->life = 0;
    SET_PLAYER_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
    return;
  }

  if (STATE->phase != 2) {
    (sHarpuiaMiniUpdates1[p->mode[1]])(p);
    (sHarpuiaMiniUpdates2[p->mode[1]])(p);
    HarpuiaMini_Move(p);
  } else if (STATE->life == 0) {
    (sHarpuiaMiniUpdates1[p->mode[1]])(p);
    (sHarpuiaMiniUpdates2[p->mode[1]])(p);
  }

  if (((p->body).status & BODY_STATUS_HIT) && (STATE->phase != 2)) {
    STATE->hits++;
    PlaySound(SE_MINIGAME_SCORE);
  }

  if ((p->body).status & BODY_STATUS_WHITE) {
    if (STATE->life != 0) {
      STATE->life--;
      PlaySound(SE_HARPUIA_DAMAGE);
      PlaySound(SE_NOT_ALLOWED);
      (p->mg).harpuia.exitTimer = 90;
      if (STATE->life == 0) {
        p->mode[1] = HARPUIA_MINI_DEFEATED, p->mode[2] = 0;
      }
    }
  }
  if (STATE->life == 0) {
    if ((p->mg).harpuia.exitTimer != 0) {
      (p->mg).harpuia.exitTimer--;
    }
    if ((p->mg).harpuia.exitTimer == 1) {
      EXIT_BODY(p);
    }
  }

  (p->mg).harpuia.falcon->pos.x = p->pos.x;
  (p->mg).harpuia.falcon->pos.y = p->pos.y;
  if ((p->mg).harpuia.falcon->link != NULL) {
    (p->mg).harpuia.falcon->link->pos.x = p->pos.x;
    (p->mg).harpuia.falcon->link->pos.y = p->pos.y;
  }

  if (p->pos.y - PIXEL(100) > PIXEL(320)) {
    PlaySound(SE_HARPUIA_DAMAGE);
    PlaySound(SE_NOT_ALLOWED);
    STATE->life = 0;
    SET_PLAYER_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }
}

static void HarpuiaMini_Die(Player* p) {
  p->flags &= ~DISPLAY;
  p->flags &= ~FLIPABLE;
  EXIT_BODY(p);
  SET_PLAYER_ROUTINE(p, ENTITY_DISAPPEAR);
}

static bool32 HarpuiaMini_Mode0Input(Player* _) { return TRUE; }

static void HarpuiaMini_Mode0(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 33));
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[1] = HARPUIA_MINI_RUN, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 HarpuiaMini_Mode1Input(Player* p) {
  if ((((HarpuiaMinigameState*)p->owner)->phase == 1) && (gInput[0].pressed & B_BUTTON)) {
    p->mode[1] = HARPUIA_MINI_ATTACK, p->mode[2] = 0;
  }
  return TRUE;
}

static void HarpuiaMini_Mode1(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 33));
      Hitbox_SetDefs(&p->body, &sHarpuiaMiniHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static bool32 HarpuiaMini_Mode2Input(Player* p) {
  if ((p->mode[2] >= 2) && (gInput[0].pressed & B_BUTTON)) {
    p->mode[1] = HARPUIA_MINI_ATTACK, p->mode[2] = 0;
  }
  return TRUE;
}

static void HarpuiaMini_Mode2(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 33));
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 10;
        p->mode[2]++;
      } else if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 10;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[1] = HARPUIA_MINI_RUN, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 HarpuiaMini_Mode3Input(Player* p) {
  if ((p->mode[2] == 1) && ((p->motion).cmdIdx > 3) && (gInput[0].pressed & B_BUTTON)) {
    p->mode[3] = 1;  // 2 段目を斬る
  }
  return TRUE;
}

// 斬る, 1 段目の途中でもう一度 B ボタンを押していれば 2 段目も斬る, 斬り終わりのコマで攻撃の当たり判定を外す
static void HarpuiaMini_Mode3(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 34));
      Hitbox_SetDefs(&p->body, &sHarpuiaMiniHitboxDefs[1]);
      PlaySound(SE_HARPUIA_ATK);
      p->mode[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 5 && p->motion.duration == 1) {
        Hitbox_SetDefs(&p->body, &sHarpuiaMiniHitboxDefs[0]);
      }
      if (IsSpriteAnimEnd(p)) {
        if (p->mode[3] == 1) {
          p->mode[2]++;
        } else {
          p->mode[1] = HARPUIA_MINI_RUN, p->mode[2] = 0;
        }
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 35));
      Hitbox_SetDefs(&p->body, &sHarpuiaMiniHitboxDefs[1]);
      PlaySound(SE_HARPUIA_ATK);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 4 && p->motion.duration == 1) {
        Hitbox_SetDefs(&p->body, &sHarpuiaMiniHitboxDefs[0]);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = HARPUIA_MINI_RUN, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 HarpuiaMini_Mode4Input(Player* _) { return TRUE; }

static void HarpuiaMini_Mode4(Player* p) {
  s32 dy;

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 33));
      EXIT_BODY(p);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y <= PIXEL(300)) {
        dy = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
        if (dy == 0) {
          dy = Collision_PushOutUpTilesOnly(p->pos.x + PIXEL(26), p->pos.y);
          if (dy == 0) {
            dy = Collision_PushOutUpTilesOnly(p->pos.x - PIXEL(26), p->pos.y);
          }
        }
        if (dy != 0) {
          p->pos.y += dy;
        }
      }
      if (p->pos.y - PIXEL(100) > PIXEL(320)) {
        VELOCITY(p)->y = 0;
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 前の壁で押し戻し, A ボタンでジャンプして着地させる, 足元の床が無くなると落ち始める
static void HarpuiaMini_Move(Player* p) {
  s32 d, floor;

  if (p->pos.y > PIXEL(300)) {
    d = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(26), PIXEL(300));
  } else {
    d = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(26), p->pos.y);
  }
  if (d != 0) {
    p->pos.x += d;
  }

  if (!(p->mg).harpuia.airborne && (STATE->phase == 1) && (gInput[0].pressed & A_BUTTON)) {
    (p->mg).harpuia.airborne = TRUE;
    (p->mg).harpuia.rising = TRUE;
    VELOCITY(p)->y = -PIXEL(5.25);
  }

  if ((p->mg).harpuia.airborne == TRUE) {
    if (!(gInput[0].held & A_BUTTON) && (VELOCITY(p)->y < 0)) {
      VELOCITY(p)->y = 0;
      (p->mg).harpuia.rising = FALSE;
    }
    if (((p->mg).harpuia.rising == TRUE) && (VELOCITY(p)->y > 0)) {
      VELOCITY(p)->y = 0;
      (p->mg).harpuia.rising = FALSE;
    }
    VELOCITY(p)->y += PIXEL(0.172);
    if (VELOCITY(p)->y > PIXEL(7)) {
      VELOCITY(p)->y = PIXEL(7);
    }
    p->pos.y += VELOCITY(p)->y;

    if (((p->mg).harpuia.groundY != 0x7FFFFFFF) && (p->pos.y <= (p->mg).harpuia.groundY)) {
      d = Collision_PushOutUpTilesOnly(p->pos.x - PIXEL(26), p->pos.y + VELOCITY(p)->y);
      floor = Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(26), p->pos.y);
      if (d != 0 && floor <= (p->mg).harpuia.groundY) {
        p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(26), p->pos.y - PIXEL(16));
        (p->mg).harpuia.airborne = FALSE;
        (p->mg).harpuia.rising = FALSE;
      } else {
        d = Collision_PushOutUpTilesOnly(p->pos.x + PIXEL(26), p->pos.y + VELOCITY(p)->y);
        floor = Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(26), p->pos.y);
        if (d != 0 && floor <= (p->mg).harpuia.groundY) {
          p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(26), p->pos.y - PIXEL(16));
          (p->mg).harpuia.airborne = FALSE;
          (p->mg).harpuia.rising = FALSE;
        } else {
          d = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + VELOCITY(p)->y);
          floor = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
          if (d != 0 && floor <= (p->mg).harpuia.groundY) {
            p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y - PIXEL(16));
            (p->mg).harpuia.airborne = FALSE;
            (p->mg).harpuia.rising = FALSE;
          }
        }
      }
    }
  } else {
    d = Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(26), p->pos.y);
    if (d != p->pos.y) {
      d = Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(26), p->pos.y);
      if (d != p->pos.y) {
        d = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
        if (d != p->pos.y) {
          (p->mg).harpuia.airborne = TRUE;
          (p->mg).harpuia.rising = TRUE;
          VELOCITY(p)->y = 0;
          if (d > (p->mg).harpuia.groundY) {
            (p->mg).harpuia.groundY = 0x7FFFFFFF;
            (p->mg).harpuia.unk_a = 120;
          }
        }
      }
    }
  }
}

#undef STATE

static const HitboxDef sHarpuiaMiniHitboxDefs[7] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-36), PIXEL(28), PIXEL(50)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-23), PIXEL(-56), PIXEL(26), PIXEL(56)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), PIXEL(-76), PIXEL(36), PIXEL(23)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-36), PIXEL(28), PIXEL(50)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-23), PIXEL(-56), PIXEL(26), PIXEL(56)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), PIXEL(-76), PIXEL(36), PIXEL(23)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-36), PIXEL(28), PIXEL(50)},
           },
};  // 0x0835EAF8
