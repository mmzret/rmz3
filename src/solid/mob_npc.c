#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "messages.h"
#include "mod.h"
#include "msg_window.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "solid.h"
#include "stagerun.h"
#include "strings.h"
#include "system_data.h"
#include "text.h"
#include "tile.h"
#include "world_collision.h"

// レジスタンスベースのモブキャラ
typedef struct MobNPC {
  HITBOX_ENTITY_HDR;     // 0x00
  s32 homeX;             // 0xB4, 歩き回る範囲の中心
  u8 walkRange;          // 0xB8, 歩き回る範囲の半径 (ピクセル)
  bool8 facePlayer;      // 0xB9, 話しかけられたらプレイヤーの方を向くか
  MsgID textID;          // 0xBA, 表示中の会話文
  s16 walkSpeed;         // 0xBC, 0 なら歩かない
  MotionID standMotion;  // 0xBE
  MotionID walkMotion;   // 0xC0
  MotionID talkMotion;   // 0xC2
} MobNPC;
static_assert(sizeof(MobNPC) == sizeof(Solid));

typedef void (*MobNPCFunc)(MobNPC*);

static const HitboxDef sMobNPCHitboxDefs[3];
static const MotionID sMobNPCMotions[27];

typedef MsgID (*TalkFunc)(MobNPC*);

static const MobNPCFunc sMobNPCInits[27];
static const TalkFunc sMobNPCTalks[27];

static const SolidFunc sMobNPCUpdates[5];

static void MobNPC_Init(MobNPC*);
static void MobNPC_Update(MobNPC*);
static void MobNPC_Die(MobNPC*);

const SolidRoutine gMobNPCRoutine = {
    [ENTITY_INIT] = (SolidFunc)MobNPC_Init,
    [ENTITY_UPDATE] = (SolidFunc)MobNPC_Update,
    [ENTITY_DIE] = (SolidFunc)MobNPC_Die,
    [ENTITY_DISAPPEAR] = (SolidFunc)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void MobNPC_Init(MobNPC* p) {
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, p->work[1]);
  p->renderPrio = 28;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  p->homeX = p->pos.x;
  (sMobNPCInits[p->work[0]])(p);
}

static void MobNPC_Stand(MobNPC* p);
static void MobNPC_Walk(MobNPC* p);
static void MobNPC_TurnAround(MobNPC* p);
void MobNPC_Talk(MobNPC* p);
static void MobNPC_EndTalk(MobNPC* p);

static void MobNPC_Update(MobNPC* p) {
  static const MobNPCFunc sMobNPCUpdates[5] = {
      MobNPC_Stand,
      MobNPC_Walk,
      MobNPC_TurnAround,
      MobNPC_Talk,
      MobNPC_EndTalk,
  };

  if ((p->mode[1] < ENTITY_DISAPPEAR) && ((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
    p->mode[1] = ENTITY_DISAPPEAR;
    p->mode[2] = 0;
  }
  (sMobNPCUpdates[p->mode[1]])(p);
}

static void MobNPC_Die(MobNPC* p) { SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR); }

static void MobNPC_Stand(MobNPC* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, p->standMotion);
    p->work[2] = 64;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if ((p->walkSpeed != 0) && (--p->work[2] == 0xff)) {
    p->mode[1] = 1;
    p->mode[2] = 0;
  }
}

// 残差は walkSpeed >> 2 の読み込みが ldrsh+asrs (原典) でなく ldrh+lsls/asrs になる1か所のみ
// 試済: 足し算の順序入れ替え, d.x の三項演算子化, int 変数に受ける, (s32) に広げてからずらす, work[2] に入れてから乱数を += する (いずれも改善なし), / 4 は負の数の補正が入って悪化
NON_MATCH static void MobNPC_Walk(MobNPC* p) {
#ifdef NONMATCHING_C
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, p->walkMotion);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = p->walkSpeed;
    } else {
      VELOCITY(p)->x = -p->walkSpeed;
    }
    p->work[2] = (p->walkSpeed >> 2) + (RANDOM(gRng) & 63);
    p->mode[2]++;
  }

  UpdateSpriteAnimation(p);
  if (p->flags & X_FLIP) {
    if (Collision_GetAttrAt(p->pos.x + PIXEL(10), p->pos.y) || (p->pos.x > p->homeX + (p->walkRange << 8))) {
      p->mode[1] = 2;
      p->mode[2] = 0;
      return;
    }
  } else {
    if (Collision_GetAttrAt(p->pos.x - PIXEL(10), p->pos.y) || (p->pos.x < p->homeX - (p->walkRange << 8))) {
      p->mode[1] = 2;
      p->mode[2] = 0;
      return;
    }
  }

  if (--p->work[2] == 0xFF) {
    if (RANDOM(gRng) & 1) {
      p->mode[1] = 0;
    } else {
      p->mode[1] = 2;
    }
    p->mode[2] = 0;
    return;
  }
  p->pos.x += VELOCITY(p)->x;
#else
  INCFUNC("asm/func/MobNPC_Walk.inc");
#endif
}

static void MobNPC_TurnAround(MobNPC* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, p->standMotion);
    p->work[2] = 64;
    p->mode[2]++;
  }

  UpdateSpriteAnimation(p);

  p->work[2]--;
  if (p->work[2] == 0xFF) {
    SET_FACING(p, (p->flags & X_FLIP) == 0);  // Toggle
    VELOCITY(p)->x = -VELOCITY(p)->x;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 話しかけられたときの会話, 改造カードによっては続きのテキストを表示する
void MobNPC_Talk(MobNPC* p) {
  if (p->mode[2] == 0) {
    p->textID = (sMobNPCTalks[p->work[0]])(p);
    MsgWin_ShowMessage(p->textID);
    SetSpriteAnimation(p, p->talkMotion);
    if (p->facePlayer) {
      SET_FACING(p, p->pos.x < pZero2->pos.x);
    }
    p->mode[2]++;
  }

  UpdateSpriteAnimation(p);
  if (IS_MSG_OPEN()) {
    return;
  }

  if (FLAG(gSystemSaveData.flags, MOD_68)) {
    if (p->textID == 0x29E) {
      p->textID = 0x29F;
      MsgWin_ShowMessage(p->textID);
      return;
    }
    if (p->textID == 0x2A0) {
      p->textID = 0x2A1;
      MsgWin_ShowMessage(p->textID);
      return;
    }
    if (p->textID == 0x2A2) {
      p->textID = 0x2A3;
      MsgWin_ShowMessage(p->textID);
      return;
    }
  }

  if (FLAG(gSystemSaveData.flags, MOD_59)) {
    if (p->textID == 0x2A7) {
      p->textID = 0x2A8;
      MsgWin_ShowMessage(p->textID);
      return;
    }
    if (p->textID == 0x2A9) {
      p->textID = 0x2AA;
      MsgWin_ShowMessage(p->textID);
      return;
    }
    if (p->textID == 0x2AB) {
      p->textID = 0x2AC;
      MsgWin_ShowMessage(p->textID);
      return;
    }
  }

  gInChat = FALSE;
  p->mode[1] = 4, p->mode[2] = 0;
}

// 会話を終えたあと, 会話の内容に応じてシークレットディスクや E クリスタルを渡す
// 残差はディスクのビットを立てる |= のレジスタ割り当て (ldrb と定数の r0/r1 が逆) のみ
// 試済: static inline に切り出す, ポインタを局所変数に受ける, OR の左右を入れ替える, ID を s32 変数に受ける (いずれも変化なし)
NON_MATCH static void MobNPC_EndTalk(MobNPC* p) {
#ifdef NONMATCHING_C
  UpdateSpriteAnimation(p);
  if ((p->textID == 0x241) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_107_500EC));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_107_500EC));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if ((p->textID == 0x2CF) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_107_500EC));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_107_500EC));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if ((p->textID == 0x247) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_CREA));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_CREA));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if ((p->textID == 0x24E) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_HIBOU));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_HIBOU));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if ((p->textID == 0x253) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_MENART));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_MENART));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if (p->textID == 0x25A) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_ANDREW));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_ANDREW));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if (p->textID == 0x25D) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_ELF_MAILLA));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_ELF_MAILLA));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if ((p->textID == 0x271) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_HIRONDELLE));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_HIRONDELLE));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if (p->textID == 0x284) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_DOIGT));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_DOIGT));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if (p->textID == 0x2A6) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_ELF_BEENIPE));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_ELF_BEENIPE));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if (p->textID == 0x2C8) {
    gECrystalGainAmount += 32;
  }
  if (p->textID == 0x2C0) {
    gECrystalGainAmount += 52;
  }
  if (p->textID == 0x2C2) {
    gECrystalGainAmount += 32;
  }
  if (p->textID == 0x2C4) {
    gECrystalGainAmount += 52;
  }
  if (p->textID == 0x2C6) {
    gECrystalGainAmount += 40;
  }
  if (p->textID == 0x2BC) {
    gECrystalGainAmount += 32;
  }
  if (p->textID == 0x2BE) {
    gECrystalGainAmount += 52;
  }
  if (p->textID == 0x2BA) {
    gECrystalGainAmount += 100;
  }
  if (p->textID == 0x2CA) {
    gECrystalGainAmount += 52;
  }
  if ((p->textID == 0x2B6) && (MSG->nextLabel == 9)) {
    gECrystalGainAmount += 200;
    gRunProgress.progress.vars[24]++;
  }
  if (p->textID == 0x2B4) {
    gECrystalGainAmount += 52;
  }
  if ((p->textID == 0x2B1) && (MSG->nextLabel == 9)) {
    UNLOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_ELF_ELPHY));
    gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_ELF_ELPHY));
    MsgWin_Show(MSG_GOT_DISK, 0x5A);
  }
  if (p->textID == 0x2B8) {
    gECrystalGainAmount += 80;
  }
  p->mode[1] = 0;
  p->mode[2] = 0;
#else
  INCFUNC("asm/func/MobNPC_EndTalk.inc");
#endif
}

static void MobNPC_InitAndrew(MobNPC* p) {
  if (FLAG(gSystemSaveData.flags, MOD_YOUNG_ANDREW)) {
    p->standMotion = MOTION(OM189_FAUCON, 0);
    p->walkMotion = MOTION(OM189_FAUCON, 0);
    p->talkMotion = MOTION(OM189_FAUCON, 0);
    p->facePlayer = TRUE;
    p->walkRange = 0;
    p->walkSpeed = 0;
  } else {
    p->standMotion = sMobNPCMotions[p->work[0]];
    p->walkMotion = sMobNPCMotions[p->work[0]] + 1;
    p->talkMotion = sMobNPCMotions[p->work[0]];
    p->facePlayer = TRUE;
    p->walkRange = 48;
    p->walkSpeed = 0xC0;
  }
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->mode[1] = 1;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetAndrewMsgID(MobNPC* p) {
  if (FLAG(gSystemSaveData.flags, MOD_YOUNG_ANDREW)) {
    if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
      if (gRunProgress.progress.vars[3] < 4) {
        gRunProgress.progress.vars[3] = 4;
        return 0x2D1;
      }
      return 0x2D2;
    }
    if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
      if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_107_500EC))) {
        return 0x2D0;
      }
      return 0x2CF;
    }
    if (gRunProgress.progress.vars[3] == 0) {
      gRunProgress.progress.vars[3] = 1;
      return 0x2CC;
    }
    if (gRunProgress.progress.vars[3] == 1) {
      gRunProgress.progress.vars[3] = 2;
      return 0x2CD;
    }
    gRunProgress.progress.vars[3] = 3;
    return 0x2CE;
  }

  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[3] < 4) {
      gRunProgress.progress.vars[3] = 4;
      return 0x242;
    }
    return 0x243;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_107_500EC))) {
      return 0x2D3;
    }
    return 0x241;
  }
  if (gRunProgress.progress.vars[3] == 0) {
    gRunProgress.progress.vars[3] = 1;
    return 0x23D;
  }
  if (gRunProgress.progress.vars[3] == 1) {
    gRunProgress.progress.vars[3] = 2;
    return 0x23E;
  }
  gRunProgress.progress.vars[3] = 3;
  return 0x23F;
}

static void MobNPC_InitAlouette(MobNPC* p) {
  if (FLAG(gSystemSaveData.flags, MOD_ALOUETTE_DRESS)) {
    p->standMotion = sMobNPCMotions[p->work[0]] + 2;
    p->walkMotion = sMobNPCMotions[p->work[0]] + 3;
    p->talkMotion = sMobNPCMotions[p->work[0]] + 2;
    ForceEntityPalette(p, 9);
  } else {
    p->standMotion = sMobNPCMotions[p->work[0]];
    p->walkMotion = sMobNPCMotions[p->work[0]] + 1;
    p->talkMotion = sMobNPCMotions[p->work[0]];
    ForceEntityPalette(p, 7);
  }
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->facePlayer = TRUE;
  p->walkRange = 16;
  p->walkSpeed = PIXEL(1);
  p->mode[1] = 1;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetAlouetteMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[4] < 4) {
      gRunProgress.progress.vars[4] = 4;
      return 0x249;
    }
    return 0x24A;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[4] < 3) {
      gRunProgress.progress.vars[4] = 3;
      return 0x246;
    }
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_CREA))) {
      return 0x248;
    }
    return 0x247;
  }
  if (gRunProgress.progress.vars[4] == 0) {
    gRunProgress.progress.vars[4] = 1;
    return 0x244;
  }
  gRunProgress.progress.vars[4] = 2;
  return 0x245;
}

static void MobNPC_InitHibou(MobNPC* p) {
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]] + 1;
  p->talkMotion = sMobNPCMotions[p->work[0]];
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->facePlayer = TRUE;
  p->walkRange = 48;
  p->walkSpeed = PIXEL(1);
  p->mode[1] = 1;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetHibouMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[5] < 3) {
      gRunProgress.progress.vars[5] = 3;
      return 0x250;
    }
    return 0x251;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_HIBOU))) {
      return 0x24F;
    }
    return 0x24E;
  }
  if (gRunProgress.progress.vars[5] == 0) {
    gRunProgress.progress.vars[5] = 1;
    return 0x24C;
  }
  gRunProgress.progress.vars[5] = 2;
  return 0x24D;
}

static void MobNPC_InitMenart(MobNPC* p) {
  INIT_BODY(p, &sMobNPCHitboxDefs[1], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = FALSE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetMenartMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[6] < 3) {
      gRunProgress.progress.vars[6] = 3;
      return 0x257;
    }
    return 0x258;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[6] < 2) {
      gRunProgress.progress.vars[6] = 2;
      return 0x255;
    }
    return 0x256;
  }
  if (gRunProgress.progress.vars[6] == 0) {
    gRunProgress.progress.vars[6] = 1;
    return 0x252;
  }
  if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_MENART))) {
    return 0x254;
  }
  return 0x253;
}

static void MobNPC_InitRocinolle(MobNPC* p) {
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetRocinolleMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[12] < 2) {
      gRunProgress.progress.vars[12] = 2;
      return 0x25C;
    }
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_ELF_MAILLA))) {
      return 0x25E;
    }
    return 0x25D;
  }
  if (gRunProgress.progress.vars[12] == 0) {
    gRunProgress.progress.vars[12] = 1;
    return 0x259;
  }
  if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_ANDREW))) {
    return 0x25B;
  }
  return 0x25A;
}

static void MobNPC_InitHirondelle(MobNPC* p) {
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetHirondelleMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_HIRONDELLE))) {
      return 0x272;
    }
    return 0x271;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[7] < 2) {
      gRunProgress.progress.vars[7] = 2;
      return 0x26E;
    }
    if (gRunProgress.progress.vars[7] < 3) {
      gRunProgress.progress.vars[7] = 3;
      return 0x26F;
    }
    return 0x270;
  }
  if (gRunProgress.progress.vars[7] == 0) {
    gRunProgress.progress.vars[7] = 1;
    return 0x26C;
  }
  return 0x26D;
}

static void MobNPC_InitPic(MobNPC* p) {
  INIT_BODY(p, &sMobNPCHitboxDefs[1], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = FALSE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetPicMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[8] < 3) {
      gRunProgress.progress.vars[8] = 3;
      return 0x277;
    }
    return 0x278;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[8] < 2) {
      gRunProgress.progress.vars[8] = 2;
      return 0x275;
    }
    return 0x276;
  }
  if (gRunProgress.progress.vars[8] == 0) {
    gRunProgress.progress.vars[8] = 1;
    return 0x273;
  }
  return 0x274;
}

static void MobNPC_InitPerroquiet(MobNPC* p) {
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]] + 1;
  p->talkMotion = sMobNPCMotions[p->work[0]];
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->facePlayer = TRUE;
  p->walkRange = 48;
  p->walkSpeed = PIXEL(1);
  p->mode[1] = 1;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetPerroquietMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[9] < 3) {
      gRunProgress.progress.vars[9] = 3;
      return 0x27D;
    }
    return 0x27E;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[9] < 2) {
      gRunProgress.progress.vars[9] = 2;
      return 0x27B;
    }
    return 0x27C;
  }
  if (gRunProgress.progress.vars[9] == 0) {
    gRunProgress.progress.vars[9] = 1;
    return 0x279;
  }
  return 0x27A;
}

static void MobNPC_InitDoigt(MobNPC* p) {
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetDoigtMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[10] < 3) {
      gRunProgress.progress.vars[10] = 3;
      return 0x283;
    }
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_DOIGT))) {
      return 0x285;
    }
    return 0x284;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[10] < 2) {
      gRunProgress.progress.vars[10] = 2;
      return 0x281;
    }
    return 0x282;
  }
  if (gRunProgress.progress.vars[10] == 0) {
    gRunProgress.progress.vars[10] = 1;
    return 0x27F;
  }
  return 0x280;
}

static void MobNPC_InitAutruche(MobNPC* p) {
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetAutrucheMsgID(MobNPC* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    if (gRunProgress.progress.vars[11] < 3) {
      gRunProgress.progress.vars[11] = 3;
      return 0x28A;
    }
    return 0x28B;
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (gRunProgress.progress.vars[11] < 2) {
      gRunProgress.progress.vars[11] = 2;
      return 0x288;
    }
    return 0x289;
  }
  if (gRunProgress.progress.vars[11] == 0) {
    gRunProgress.progress.vars[11] = 1;
    return 0x286;
  }
  return 0x287;
}

static void MobNPC_InitFaucon(MobNPC* p) {
  switch (p->work[0]) {
    case MOB_12: {
      if (!FLAG(gSystemSaveData.flags, MOD_92)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_13: {
      if (!FLAG(gSystemSaveData.flags, MOD_52EC_2F)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_14: {
      if (!FLAG(gSystemSaveData.flags, MOD_86)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_15: {
      if (!FLAG(gSystemSaveData.flags, MOD_87)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_16: {
      if (!FLAG(gSystemSaveData.flags, MOD_90)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_17: {
      if (!FLAG(gSystemSaveData.flags, MOD_32EC_2B)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_18: {
      if (!FLAG(gSystemSaveData.flags, MOD_52EC_2C)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_19: {
      if (!FLAG(gSystemSaveData.flags, MOD_100EC)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
    case MOB_20: {
      if (!FLAG(gSystemSaveData.flags, MOD_93)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
  }
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetFauconMsgID(MobNPC* p) {
  switch (p->work[0]) {
    case MOB_10: {
      if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
        return 0x2A2;
      }
      if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
        return 0x2A0;
      }
      break;
    }
    case MOB_11: {
      if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
        return 0x2AB;
      }
      if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
        return 0x2A9;
      }
      if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_ELF_BEENIPE))) {
        return 0x2A7;
      }
      return 0x2A6;
    }
    case MOB_12: {
      if (gRunProgress.progress.vars[15] == 0) {
        gRunProgress.progress.vars[15]++;
        return 0x2C8;
      }
      return 0x2C9;
    }
    case MOB_13: {
      if (gRunProgress.progress.vars[16] == 0) {
        gRunProgress.progress.vars[16]++;
        return 0x2C0;
      }
      return 0x2C1;
    }
    case MOB_14: {
      if (gRunProgress.progress.vars[17] == 0) {
        gRunProgress.progress.vars[17]++;
        return 0x2C2;
      }
      return 0x2C3;
    }
    case MOB_15: {
      if (gRunProgress.progress.vars[18] == 0) {
        gRunProgress.progress.vars[18]++;
        return 0x2C4;
      }
      return 0x2C5;
    }
    case MOB_16: {
      if (gRunProgress.progress.vars[19] == 0) {
        gRunProgress.progress.vars[19]++;
        return 0x2C6;
      }
      return 0x2C7;
    }
    case MOB_17: {
      if (gRunProgress.progress.vars[20] == 0) {
        gRunProgress.progress.vars[20]++;
        return 0x2BC;
      }
      return 0x2BD;
    }
    case MOB_18: {
      if (gRunProgress.progress.vars[21] == 0) {
        gRunProgress.progress.vars[21]++;
        return 0x2BE;
      }
      return 0x2BF;
    }
    case MOB_19: {
      if (gRunProgress.progress.vars[22] == 0) {
        gRunProgress.progress.vars[22]++;
        return 0x2BA;
      }
      return 0x2BB;
    }
    case MOB_20: {
      if (gRunProgress.progress.vars[23] == 0) {
        gRunProgress.progress.vars[23]++;
        return 0x2CA;
      }
      return 0x2CB;
    }
  }
  return 0x29E;
}

static void MobNPC_InitKiss(MobNPC* p) {
  if (!FLAG(gSystemSaveData.flags, MOD_152EC)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetKissMsgID(MobNPC* p) {
  if (gRunProgress.progress.vars[24] == 0) {
    return 0x2B6;
  }
  return 0x2B7;
}

static void MobNPC_InitSoldier(MobNPC* p) {
  if ((p->work[0] == MOB_22) && !FLAG(gSystemSaveData.flags, MOD_14)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if ((p->work[0] == MOB_25) && !FLAG(gSystemSaveData.flags, MOD_80EC)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]] + 2;
  p->talkMotion = sMobNPCMotions[p->work[0]];
  INIT_BODY(p, &sMobNPCHitboxDefs[0], 1, NULL);
  p->facePlayer = TRUE;
  p->walkRange = 48;
  p->walkSpeed = 0xC0;
  p->mode[1] = 1;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetSoldierMsgID(MobNPC* p) {
  switch (p->work[0]) {
    case MOB_22: {
      if (gRunProgress.progress.vars[25] == 0) {
        gRunProgress.progress.vars[25]++;
        return 0x2B4;
      }
      return 0x2B5;
    }
    case MOB_23: {
      if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
        return 0x2AF;
      }
      if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
        return 0x2AE;
      }
      break;
    }
    case MOB_24: {
      if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
        return 0x2B3;
      }
      if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
        if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_ELF_ELPHY))) {
          return 0x2B2;
        }
        return 0x2B1;
      }
      return 0x2B0;
    }
    case MOB_25: {
      if (gRunProgress.progress.vars[28] == 0) {
        gRunProgress.progress.vars[28]++;
        return 0x2B8;
      }
      return 0x2B9;
    }
  }
  return 0x2AD;
}

static void MobNPC_InitCielComputer(MobNPC* p) {
  p->standMotion = sMobNPCMotions[p->work[0]];
  p->walkMotion = sMobNPCMotions[p->work[0]];
  p->talkMotion = sMobNPCMotions[p->work[0]];
  INIT_BODY(p, &sMobNPCHitboxDefs[2], 1, NULL);
  p->facePlayer = TRUE;
  p->walkRange = 0;
  p->walkSpeed = 0;
  p->mode[1] = 0;
  MobNPC_Update(p);
}

static MsgID MobNPC_GetCielComputerMsgID(MobNPC* p) { return 0x28C; }

// clang-format off
static const MobNPCFunc sMobNPCInits[27] = {
    [MOB_ANDREW] =      MobNPC_InitAndrew,
    [MOB_ALOUETTE] =    MobNPC_InitAlouette,
    [MOB_HIBOU] =       MobNPC_InitHibou,
    [MOB_MENART] =      MobNPC_InitMenart,
    [MOB_ROCINOLLE] =   MobNPC_InitRocinolle,
    [MOB_HIRONDELLE] =  MobNPC_InitHirondelle,
    [MOB_PIC] =         MobNPC_InitPic,
    [MOB_07] =          MobNPC_InitPerroquiet,
    [MOB_08] =          MobNPC_InitDoigt,
    [MOB_09] =          MobNPC_InitAutruche,
    [MOB_10] =          MobNPC_InitFaucon,
    [MOB_11] =          MobNPC_InitFaucon,
    [MOB_12] =          MobNPC_InitFaucon,
    [MOB_13] =          MobNPC_InitFaucon,
    [MOB_14] =          MobNPC_InitFaucon,
    [MOB_15] =          MobNPC_InitFaucon,
    [MOB_16] =          MobNPC_InitFaucon,
    [MOB_17] =          MobNPC_InitFaucon,
    [MOB_18] =          MobNPC_InitFaucon,
    [MOB_19] =          MobNPC_InitFaucon,
    [MOB_20] =          MobNPC_InitFaucon,
    [MOB_21] =          MobNPC_InitKiss,
    [MOB_22] =          MobNPC_InitSoldier,
    [MOB_23] =          MobNPC_InitSoldier,
    [MOB_24] =          MobNPC_InitSoldier,
    [MOB_25] =          MobNPC_InitSoldier,
    [MOB_26] =          MobNPC_InitCielComputer,
};
// clang-format on

// clang-format off
static const TalkFunc sMobNPCTalks[27] = {
    [MOB_ANDREW] =      MobNPC_GetAndrewMsgID,
    [MOB_ALOUETTE] =    MobNPC_GetAlouetteMsgID,
    [MOB_HIBOU] =       MobNPC_GetHibouMsgID,
    [MOB_MENART] =      MobNPC_GetMenartMsgID,
    [MOB_ROCINOLLE] =   MobNPC_GetRocinolleMsgID,
    [MOB_HIRONDELLE] =  MobNPC_GetHirondelleMsgID,
    [MOB_PIC] =         MobNPC_GetPicMsgID,
    [MOB_07] =          MobNPC_GetPerroquietMsgID,
    [MOB_08] =          MobNPC_GetDoigtMsgID,
    [MOB_09] =          MobNPC_GetAutrucheMsgID,
    [MOB_10] =          MobNPC_GetFauconMsgID,
    [MOB_11] =          MobNPC_GetFauconMsgID,
    [MOB_12] =          MobNPC_GetFauconMsgID,
    [MOB_13] =          MobNPC_GetFauconMsgID,
    [MOB_14] =          MobNPC_GetFauconMsgID,
    [MOB_15] =          MobNPC_GetFauconMsgID,
    [MOB_16] =          MobNPC_GetFauconMsgID,
    [MOB_17] =          MobNPC_GetFauconMsgID,
    [MOB_18] =          MobNPC_GetFauconMsgID,
    [MOB_19] =          MobNPC_GetFauconMsgID,
    [MOB_20] =          MobNPC_GetFauconMsgID,
    [MOB_21] =          MobNPC_GetKissMsgID,
    [MOB_22] =          MobNPC_GetSoldierMsgID,
    [MOB_23] =          MobNPC_GetSoldierMsgID,
    [MOB_24] =          MobNPC_GetSoldierMsgID,
    [MOB_25] =          MobNPC_GetSoldierMsgID,
    [MOB_26] =          MobNPC_GetCielComputerMsgID,
};
// clang-format on

static const MotionID sMobNPCMotions[27] = {
    MOTION(OM196_ANDREW, 0),
    MOTION(OM187_ALOUETTE, 0),
    MOTION(OM195_HIBOU, 0),
    MOTION(OM197_MENART, 0),
    MOTION(OM192_ROCINOLLE, 0),
    MOTION(OM190_HIRONDELLE, 0),
    MOTION(OM199_PIC, 0),
    MOTION(OM198_PERROQUIET, 0),
    MOTION(OM193_DOIGT, 0),
    MOTION(OM191_AUTRUCHE, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM189_FAUCON, 0),
    MOTION(OM188_KISS, 0),
    MOTION(OM130_PROLOGUE_RESISTANCE, 0),
    MOTION(OM130_PROLOGUE_RESISTANCE, 0),
    MOTION(OM130_PROLOGUE_RESISTANCE, 0),
    MOTION(OM130_PROLOGUE_RESISTANCE, 0),
    MOTION(OM196_ANDREW, 0),
};

static const HitboxDef sMobNPCHitboxDefs[3] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_CHAT,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(72), PIXEL(1)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_CHAT,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(16), PIXEL(0), PIXEL(32), PIXEL(1)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_CHAT,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(1)},
     },
};
