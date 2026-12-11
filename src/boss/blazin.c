#include "boss.h"
#include "element.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"
//
#include "entity_pool.h"
#include "projectile/blazin.h"
#include "projectile/blazin_tail.h"

typedef struct Blazin {
  HITBOX_ENTITY_HDR;        // 0x00
  u8 unk_b4;                // 0xB4
  s8 lastModes[2];          // 0xB5, 直前の 2 回の技 (同じ技が 3 回続かないようにする)
  u8 unk_b7;                // 0xB7
  Coords32 home;            // 0xB8, 床に降ろした最初の位置
  Entity* elfx;             // 0xC0, Element FX
  BlazinTail* tail;         // 0xC4
  u16 anim_c8;              // 0xC8
  u8 lastColumn;            // 0xCA, 前に跳んだ先の列 (columnX の番号)
  u8 unk_cb;                // 0xCB
  BlazinProjectile* frill;  // 0xCC, 投げているフリルブーメラン
  bool8 regrowingTail;      // 0xD0, 切られた尻尾を生やし直している途中
  u8 unk_d1[3];             // 0xD1
  s32 columnX[4];           // 0xD4, 部屋を横に 4 等分した列の中心の x
} Blazin;
static_assert(sizeof(Blazin) == sizeof(Boss));

typedef bool32 (*BlazinBoolFunc)(Blazin*);
typedef void (*BlazinFunc)(Blazin*);

Entity* CreateBossSlashedHalf(Entity*, Coords32*, MotionID, u8);

// 080fecf4, ゼロとの距離 (Blazin_GetDistanceZone) ごとの技の候補, 先頭は候補の数
static u8 sBlazinModes[3][1 + 16] = {
    {0x0A, 0x04, 0x06, 0x04, 0x05, 0x06, 0x05, 0x06, 0x05, 0x06, 0x06, 0x04, 0x03, 0x03, 0x03, 0x03, 0x03},
    {0x0B, 0x04, 0x06, 0x04, 0x05, 0x04, 0x05, 0x07, 0x05, 0x06, 0x06, 0x07, 0x04, 0x03, 0x03, 0x03, 0x03},
    {0x0C, 0x04, 0x07, 0x04, 0x05, 0x04, 0x07, 0x04, 0x04, 0x05, 0x07, 0x05, 0x07, 0x07, 0x03, 0x03, 0x03},
};

// 080fed27, A ランク以上のときの sBlazinModes
static u8 sBlazinEXModes[3][1 + 16] = {
    {0x10, 0x04, 0x06, 0x04, 0x05, 0x09, 0x05, 0x06, 0x09, 0x06, 0x06, 0x09, 0x09, 0x06, 0x09, 0x05, 0x04},
    {0x10, 0x04, 0x09, 0x04, 0x05, 0x05, 0x06, 0x04, 0x06, 0x07, 0x09, 0x07, 0x09, 0x06, 0x09, 0x05, 0x04},
    {0x10, 0x04, 0x07, 0x04, 0x04, 0x05, 0x09, 0x05, 0x07, 0x07, 0x04, 0x07, 0x09, 0x04, 0x09, 0x05, 0x07},
};

// 080fed5a
static u16 sBlazinAttackModes[5] = {0x4, 0x5, 0x6, 0x7, 0x9};

// 080fed64, チェーンバーナーで炎を吐く間の {モーション, フレーム数}
static u16 sBlazinChainBurnerSteps[13][2] = {
    {0x11, 10},
    {0x10, 10},
    {0x0F, 10},
    {0x0E, 10},
    {0x0D, 10},
    {0x0C, 10},
    {0x0B, 10},
    {0x0C, 10},
    {0x0D, 10},
    {0x0E, 10},
    {0x0F, 10},
    {0x10, 10},
    {0x11, 10},
};

// 080fed98, チェーンバーナーの構え
static u16 sBlazinChainBurnerWindup[4][2] = {
    {0x0E, 1},
    {0x0F, 1},
    {0x10, 1},
    {0x11, 1},
};

static u8 sBlazinChainBurnerAngles[16] = {0x15, 0x0E, 0x07, 0x00, 0xF9, 0xF2, 0xEB, 0xF2, 0xF9, 0x00, 0x07, 0x0E, 0x15, 0x00, 0x00, 0x00};

// 080fedb8
static Coords32 sBlazinChainBurnerOffsets[13] = {
    {0xFFFFD400, 0xFFFFF000},
    {0xFFFFD100, 0xFFFFEC00},
    {0xFFFFD000, 0xFFFFE900},
    {0xFFFFCE00, 0xFFFFE400},
    {0xFFFFD000, 0xFFFFE100},
    {0xFFFFD200, 0xFFFFDE00},
    {0xFFFFD300, 0xFFFFD700},
    {0xFFFFD200, 0xFFFFDE00},
    {0xFFFFD000, 0xFFFFE100},
    {0xFFFFCE00, 0xFFFFE400},
    {0xFFFFD000, 0xFFFFE900},
    {0xFFFFD100, 0xFFFFEC00},
    {0xFFFFD400, 0xFFFFF000},
};

// 080fee20
static s32 sBlazinTailFlameRanges[3] = {0x4000, 0x7000, 0xA000};

// 080fee2c
static u8 sBlazinFireballAngles[8] = {0x00, 0x33, 0x66, 0x9A, 0xCE, 0x00, 0x00, 0x00};

const HitboxDef gBlazinHitboxDefs[15];
const Coords32 gBlazinCoords[5];

static void Blazin_Init(Blazin* p);
static void Blazin_Update(Blazin* p);
static void Blazin_Die(Blazin* p);
static void Blazin_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

const BossRoutine gBlazinRoutine = {
    [ENTITY_INIT] = (void*)Blazin_Init,
    [ENTITY_UPDATE] = (void*)Blazin_Update,
    [ENTITY_DIE] = (void*)Blazin_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Blazin* Unused_CreateBlazin(Coords32* c, u8 n) {
  Blazin* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_BLAZIN);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Blazin_Init(Blazin* p) {
  s32 y, left, w, top;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  ResetBossBody((void*)p, &gBlazinHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Blazin_OnHit, &p->body);
  p->unk_b4 = 0;
  p->lastModes[0] = -1;
  p->lastModes[1] = p->lastModes[0];
  p->elfx = NULL;
  p->unk_b7 = 0;
  p->anim_c8 = 0;
  top = p->pos.y - PIXEL(64);
  p->pos.y = Collision_FindFloorY(p->pos.x, top);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  w = Collision_FindRightWallX(p->pos.x, y);
  left = Collision_FindLeftWallX(p->pos.x, y);
  w -= left;
  y = w >> 2;
  p->columnX[0] = left += w >> 3;
  p->columnX[1] = left + y;
  p->columnX[2] = left + y * 2;
  p->columnX[3] = left + y * 3;
  p->lastColumn = 0;
  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[1] = 0;
  p->regrowingTail = FALSE;
  p->tail = NULL;
  p->frill = NULL;
  Blazin_Update(p);
}

static bool32 nop_0803ee2c(Blazin* _);
static bool32 FUN_0803ee8c(Blazin* _);
static bool32 FUN_0803ef64(Blazin* _);
bool32 true_0803efc4(Blazin* _);
bool32 nop_0803f280(Blazin* _);
bool32 FUN_0803f3fc(Blazin* _);
bool32 nop_0803f538(Blazin* _);
bool32 nop_0803f710(Blazin* _);
bool32 FUN_0803f9a8(Blazin* _);
bool32 FUN_0803f9c0(Blazin* _);
bool32 FUN_0803fc70(Blazin* _);
bool32 FUN_0803fd58(Blazin* _);

static void Blazin_Mode0(Blazin* p);
static void Blazin_Mode1(Blazin* p);
void Blazin_Mode2(Blazin* p);
static void Blazin_Neutral(Blazin* p);
static void Blazin_JumpToColumn(Blazin* p);
static void Blazin_FrillBoomerang(Blazin* p);
static void Blazin_ChainBurner(Blazin* p);
static void Blazin_TailFlame(Blazin* p);
void Blazin_Mode8(Blazin* p);
static void Blazin_FearSprinkler(Blazin* p);
static void Blazin_Stun(Blazin* p);
static void Blazin_KnockBackDamage(Blazin* p);

static u32 Blazin_ApplyElementHit(Blazin* p);
static bool8 Blazin_DropTail(Blazin*);
static BlazinProjectile* Blazin_ThrowFrillBoomerang(Blazin* p);
static s32 Blazin_GetColumnX(Blazin* p, s32 n);
static void Blazin_FaceZero(Blazin* p);
static u16 Blazin_NextMode(Blazin* p, u32 mode, bool32 ex);
s32 Blazin_GetDistanceZone(Blazin* p);
static s32 Blazin_FindOutletNearZero(Blazin* p, u8 step);
static bool8 Blazin_CreateEXFireBall(Blazin* p, u8 outlet, u8 step, u32 delay);
static bool8 Blazin_ShootTailFlameBall(Blazin* p, u8 n);
static bool8 Blazin_ShootChainBurnerFlame(Blazin* p, u8 wave, u8 step);

static void Blazin_Update(Blazin* p) {
  static const BlazinBoolFunc sBlazinUpdates1[12] = {
      nop_0803ee2c,
      FUN_0803ee8c,
      FUN_0803ef64,
      true_0803efc4,
      nop_0803f280,
      FUN_0803f3fc,
      nop_0803f538,
      nop_0803f710,
      FUN_0803f9a8,
      FUN_0803f9c0,
      FUN_0803fc70,
      FUN_0803fd58,
  };

  static const BlazinFunc sBlazinUpdates2[12] = {
      Blazin_Mode0,
      Blazin_Mode1,
      Blazin_Mode2,
      Blazin_Neutral,
      Blazin_JumpToColumn,
      Blazin_FrillBoomerang,
      Blazin_ChainBurner,
      Blazin_TailFlame,
      Blazin_Mode8,
      Blazin_FearSprinkler,
      Blazin_Stun,
      Blazin_KnockBackDamage,
  };

  if (((p->body).status & BODY_STATUS_DEAD || (p->body).hp == 0) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    PlaySound(SE_BLAZIN_DEATH);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[3] = 1;
    } else {
      p->mode[3] = 0;
    }
    Blazin_Die(p);
  } else {
    BlazinTail* tail = p->tail;
    if (tail != NULL && tail->mode[0] > ENTITY_UPDATE) {
      p->tail = NULL;
      Blazin_DropTail(p);
      p->anim_c8 = 21;
    }
    sBlazinUpdates1[p->mode[1]](p);
    Blazin_ApplyElementHit(p);
    sBlazinUpdates2[p->mode[1]](p);
  }
}

static void Blazin_Death0(Blazin* p);
static void Blazin_Death1(Blazin* p);

static void Blazin_Die(Blazin* p) {
  static const BlazinFunc sBlazinDeads[2] = {
      Blazin_Death0,
      Blazin_Death1,
  };
  (sBlazinDeads[p->mode[1]])(p);
}

static void Blazin_Death0(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      if (isSoundPlaying(SE_COPYX_FIRESHOT)) StopSound(SE_COPYX_FIRESHOT);
      if (isSoundPlaying(SE_BLAZIN_EX)) StopSound(SE_BLAZIN_EX);
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] == 0) p->mode[2]++;
      }
      break;
    }

    case 2: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 倒されたときの演出, 斬られていれば体が上下に分かれ, イベントの合図を待って爆発して消える
static void Blazin_Death1(Blazin* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 3));
      if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD) && p->mode[3] == 1) {
        p->mode[2] = 1;
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      // FAKEMATCH(plus-minus-n)
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        c.x -= PIXEL(0);
        c.y -= PIXEL(32);
      } else {
        c.x += PIXEL(0);
        c.y -= PIXEL(32);
      }
      if (p->work[1] == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->work[1] == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      PlaySound(SE_LIGHT);
      p->mode[2]++;
      break;
    }
    case 3: {
      if (p->tail != NULL) {
        CreateBossSlashedHalf((Entity*)p, &p->pos, MOTION(CM162_BLAZIN, 5), (p->flags & X_FLIP) != 0);
      } else {
        CreateBossSlashedHalf((Entity*)p, &p->pos, MOTION(CM162_BLAZIN, 26), (p->flags & X_FLIP) != 0);
      }
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 4));
      UpdateSpriteAnimation(p);
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] != 0) break;
      }
      FALLTHROUGH;
    }
    case 11: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2] = 20;
      }
      break;
    }
    case 20: {
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      if (p->mode[3] == 1) {
        if (!(p->flags & X_FLIP)) {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&gBlazinCoords[3]);
        } else {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&gBlazinCoords[4]);
        }
      } else {
        if (!(p->flags & X_FLIP)) {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&gBlazinCoords[1]);
        } else {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&gBlazinCoords[2]);
        }
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      if ((p->elfx)->mode[0] >= 2) {
        p->mode[2]++;
      }
      break;
    }
    case 24: {
      p->work[2] = 48;
      gStageRun.vm.active |= VM_FLAG1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->flags &= ~DISPLAY;
      }
      break;
    }
  }
}

static bool32 nop_0803ee2c(Blazin* _) { return TRUE; }

static void Blazin_Mode0(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 FUN_0803ee8c(Blazin* _) { return TRUE; }

static void Blazin_Mode1(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 26;
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 39));
      PlaySound(SE_BLAZIN_PREBATTLE);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      if ((p->work[2] == 0) || (--p->work[2]) == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 40));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if ((p->work[2] == 0) || (--p->work[2]) == 0) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
    default: {
      break;
    }
  }
}

static bool32 FUN_0803ef64(Blazin* _) { return TRUE; }

void Blazin_Mode2(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      p->tail = NULL;
      p->tail = createBlazinTail((void*)p, 2);
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) p->mode[1] = 3, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_0803efc4(Blazin* _) { return TRUE; }

// 着地して待ち, ゼロとの距離に応じて次の技を選ぶ, 同じ技は 3 回続けない
static void Blazin_Neutral(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->pos.y == Collision_FindFloorY(p->pos.x, p->pos.y)) {
        SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8));
      } else {
        GotoSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 1), 1, 0);
      }
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
      if (p->mode[3] == 0xFF) {
        p->work[3] = 1;
        p->mode[3] = 0;
      } else {
        p->work[3] = 36;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UNK_COORD(p)->y += PIXEL(1) / 4;
      if (UNK_COORD(p)->y > PIXEL(7)) UNK_COORD(p)->y = PIXEL(7);
      p->pos.y += UNK_COORD(p)->y;
      if (p->pos.y > y) {
        SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8));
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      s32 y = Collision_FindFloorY(p->pos.x, p->pos.y);
      Blazin_FaceZero(p);
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->y += PIXEL(1) / 4;
      if (UNK_COORD(p)->y > PIXEL(7)) UNK_COORD(p)->y = PIXEL(7);
      p->pos.y += UNK_COORD(p)->y;
      if (p->pos.y > y) p->pos.y = y;
      if (p->pos.y == Collision_FindFloorY(p->pos.x, p->pos.y)) {
        if ((p->work[3] != 0) && (--p->work[3] == 0)) {
          u32 mode, idx;
          s32 d;
          if (p->lastModes[0] == p->lastModes[1]) {
            if ((gScore.total)->rank > RANK_B) {
              d = Blazin_GetDistanceZone(p);
              idx = RANDOM(gRng) % sBlazinEXModes[d][0];
              mode = sBlazinEXModes[d][1 + idx];
              if (mode == p->lastModes[0]) mode = Blazin_NextMode(p, mode, TRUE);
              p->mode[1] = mode, p->mode[2] = 0;
            } else {
              d = Blazin_GetDistanceZone(p);
              idx = RANDOM(gRng) % sBlazinModes[d][0];
              mode = sBlazinModes[d][1 + idx];
              if (mode == p->lastModes[0]) mode = Blazin_NextMode(p, mode, FALSE);
              p->mode[1] = mode, p->mode[2] = 0;
            }
          } else {
            if ((gScore.total)->rank > RANK_B) {
              d = Blazin_GetDistanceZone(p);
              idx = RANDOM(gRng) % sBlazinEXModes[d][0];
              mode = sBlazinEXModes[d][1 + idx];
              p->mode[1] = mode, p->mode[2] = 0;
            } else {
              d = Blazin_GetDistanceZone(p);
              idx = RANDOM(gRng) % sBlazinModes[d][0];
              mode = sBlazinModes[d][1 + idx];
              p->mode[1] = mode, p->mode[2] = 0;
            }
          }
          p->lastModes[1] = p->lastModes[0];
          p->lastModes[0] = mode;
        }
      }
      break;
    }
  }
}

bool32 nop_0803f280(Blazin* _) { return TRUE; }

// 前と違う列を選んでそこへ跳ぶ
static void Blazin_JumpToColumn(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 x;
      u32 col = RANDOM(gRng) & 3;
      if (col == p->lastColumn) col = (col + 1) & 3;
      p->lastColumn = col;
      x = Blazin_GetColumnX(p, col);
      p->work[2] = 48;
      VELOCITY(p)->x = (x - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(PIXEL(288) / p->work[2]);
      p->work[2]--;
      p->work[3] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Blazin_FaceZero(p);
      if ((p->work[3] == 0) || (--p->work[3] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 1));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 2));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_0803f3fc(Blazin* _) { return TRUE; }

// フリルブーメラン, フリルを投げて戻ってくるのを待つ
static void Blazin_FrillBoomerang(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 6));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[5]);
      p->frill = Blazin_ThrowFrillBoomerang(p);
      PlaySound(SE_BLAZIN_FRILL_BOOM);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->work[3] == 0) && (p->tail == NULL)) {
        GotoSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 6), 4, 0);
        p->work[3] = 1;
      }
      UpdateSpriteAnimation(p);
      if ((p->frill)->mode[0] > ENTITY_UPDATE) {
        p->frill = NULL;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_0803f538(Blazin* _) { return TRUE; }

// チェーンバーナー, 構えてから火炎放射の向きを上下に振りながら炎を吐き続ける
static void Blazin_ChainBurner(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 10));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[11]);
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, sBlazinChainBurnerWindup[p->work[3]][0] + p->anim_c8));
      p->work[2] = sBlazinChainBurnerWindup[p->work[3]][1];
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        if (++p->work[3] > 3) {
          p->mode[2]++;
        } else {
          SetSpriteAnimation(p, MOTION(CM162_BLAZIN, sBlazinChainBurnerWindup[p->work[3]][0] + p->anim_c8));
          p->work[2] = sBlazinChainBurnerWindup[p->work[3]][1];
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->mode[3] = 0;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, sBlazinChainBurnerSteps[p->work[3]][0] + p->anim_c8));
      p->work[2] = sBlazinChainBurnerSteps[p->work[3]][1];
      PlaySound(SE_COPYX_FIRESHOT);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->mode[3] % 4) == 0) {
        Blazin_ShootChainBurnerFlame(p, p->work[2], p->work[3]);
      }
      p->mode[3]++;
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        if (++p->work[3] > 12) {
          p->mode[2]++;
        } else {
          SetSpriteAnimation(p, MOTION(CM162_BLAZIN, sBlazinChainBurnerSteps[p->work[3]][0] + p->anim_c8));
          p->work[2] = sBlazinChainBurnerSteps[p->work[3]][1];
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      StopSound(SE_COPYX_FIRESHOT);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_0803f710(Blazin* _) { return TRUE; }

// テイルフレイム, 尻尾から火の玉を 3 つ撃つ, 尻尾が切られていたら代わりに尻尾を生やし直す
static void Blazin_TailFlame(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->tail == NULL) {
        p->mode[2] = 10;
      } else {
        p->mode[2]++;
      }
      break;
    }
    case 1: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 18));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      p->work[3] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 3: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 19));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[9]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        s32 i;
        for (i = 0; i < p->work[3]; i++) {
          Blazin_ShootTailFlameBall(p, i);
        }
        PlaySound(SE_BLAZIN_TAIL_FLAME);
        p->work[2] = 2;
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 6: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 20));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->tail == NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
        break;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 18));
      PlaySound(SE_BLAZIN_PREBATTLE);
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 12: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 19));
      p->regrowingTail = TRUE;
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[9]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 8;
        p->mode[2]++;
      }
      break;
    }
    case 14: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->regrowingTail = FALSE;
        p->tail = NULL;
        p->tail = createBlazinTail((Entity*)p, 2);
        p->anim_c8 = 0;
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_0803f9a8(Blazin* _) { return TRUE; }

void Blazin_Mode8(Blazin* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
}

bool32 FUN_0803f9c0(Blazin* _) { return TRUE; }

// EX スキルのフィアスプリンクラー, 部屋の中央へ跳び, フリルを回しながら火の玉をばらまく
static void Blazin_FearSprinkler(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 x = Blazin_GetColumnX(p, 1) + ((Blazin_GetColumnX(p, 2) - Blazin_GetColumnX(p, 1)) >> 1);
      p->work[2] = 48;
      VELOCITY(p)->x = (x - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(PIXEL(288) / p->work[2]);
      p->work[2]--;
      p->work[3] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Blazin_FaceZero(p);
      if ((p->work[3] == 0) || (--p->work[3] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 1));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[3]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(0.25);
      if ((VELOCITY(p)->y > 0) && (p->work[3] == 0)) p->work[3] = 1;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 4: {
      PlaySound(SE_BLAZIN_EX);
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 2));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[1]);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 8));
      Hitbox_SetDefs(&p->body, &gBlazinHitboxDefs[7]);
      p->work[2] = 240;
      p->work[3] = 0;
      p->mode[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx > 1) {
        p->work[3] = Blazin_FindOutletNearZero(p, p->mode[3] / 6);
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      if ((p->mode[3] % 16) == 0) {
        Blazin_CreateEXFireBall(p, p->work[3], p->mode[3] / 6, 0);
        Blazin_CreateEXFireBall(p, p->work[3], p->mode[3] / 6, 20);
      }
      p->mode[3]++;
      UpdateSpriteAnimation(p);
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 9: {
      StopSound(SE_BLAZIN_EX);
      SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 9));
      p->work[2] = 255;
      p->mode[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_0803fc70(Blazin* _) { return TRUE; }

// 電気で痺れ, 属性の演出が消えたら (フリルを投げていればそれが戻ってから) 待機に戻る
static void Blazin_Stun(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->regrowingTail == 1) {
        p->regrowingTail = 0;
        p->tail = NULL;
        p->tail = createBlazinTail((Entity*)p, 2);
        p->anim_c8 = 0;
      }
      if (isSoundPlaying(SE_COPYX_FIRESHOT)) StopSound(SE_COPYX_FIRESHOT);
      if (isSoundPlaying(SE_BLAZIN_EX)) StopSound(SE_BLAZIN_EX);
      p->work[3] = 0;
      PlaySound(SE_BLAZIN_STUN);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->frill != NULL) && (p->tail == NULL) && (p->work[3] == 0)) {
        GotoSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 6), 4, 0);
        UpdateSpriteAnimation(p);
        p->work[3] = 1;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    if (p->frill != NULL) {
      if ((p->frill)->mode[0] > ENTITY_UPDATE) {
        p->frill = NULL;
        p->elfx = NULL;
        p->mode[1] = 3, p->mode[2] = 0;
        p->mode[3] = 0xFF;
      }
    } else {
      p->elfx = NULL;
      p->mode[1] = 3, p->mode[2] = 0;
      p->mode[3] = 0xFF;
    }
  }
}

bool32 FUN_0803fd58(Blazin* _) { return TRUE; }

Enemy* CreateBlazinTail(Entity*, Coords32*);

// リコイルロッドで叩かれてゼロと反対側へ吹き飛び, 40 フレームたったら (フリルを投げていればそれが戻ってから) 待機に戻る
static void Blazin_KnockBackDamage(Blazin* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_BLAZIN_STUN);
      if (p->regrowingTail == 1) {
        p->regrowingTail = 0;
        p->tail = NULL;
        p->tail = createBlazinTail((Entity*)p, 2);
        p->anim_c8 = 0;
      }
      if (p->frill == NULL) {
        SetSpriteAnimation(p, MOTION(CM162_BLAZIN, p->anim_c8 + 3));
      }
      if (isSoundPlaying(SE_COPYX_FIRESHOT)) StopSound(SE_COPYX_FIRESHOT);
      if (isSoundPlaying(SE_BLAZIN_EX)) StopSound(SE_BLAZIN_EX);
      if (pZero2->pos.x > p->pos.x) {
        VELOCITY(p)->x = -PIXEL(2);
      } else {
        VELOCITY(p)->x = PIXEL(2);
      }
      p->elfx = NULL;
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.032));
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(32), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      if (VELOCITY(p)->x < 0) {
        n = Collision_PushOutRight(p->pos.x - PIXEL(32), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n != 0) p->pos.y += n;
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        if (p->frill != NULL) {
          if ((p->frill)->mode[0] > ENTITY_UPDATE) {
            p->frill = NULL;
            p->mode[1] = 3, p->mode[2] = 0;
            p->mode[3] = 0xFF;
          }
        } else {
          p->mode[1] = 3, p->mode[2] = 0;
          p->mode[3] = 0xFF;
        }
      }
      break;
    }
  }
}

// 電気属性の攻撃で演出が付いたら痺れる (Blazin_Stun)
static u32 Blazin_ApplyElementHit(Blazin* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(9, (HitboxEntity*)p, gBlazinCoords);
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->mode[1] = 10, p->mode[2] = 0;
      } else {
        p->elfx = NULL;
      }
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, リコイルロッドで叩かれたらノックバックさせる
static void Blazin_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    Blazin* p = (Blazin*)body->owner;
    if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      if (p->pos.x < c1->x) {
        p->work[1] = 0xFF;
      } else {
        p->work[1] = 0xFE;
      }
    }
  }
  def = (body->opponent)->hitDef;
  if ((body->hitDef)->kind != HITBOX_GUARD && (body->hitDef)->layer.noDamage != 0xFFFFFFFF && (def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    Blazin* p = (Blazin*)body->owner;
    if (!(p->mode[1] == 11 || p->mode[1] == 5)) {
      p->mode[1] = 11, p->mode[2] = 0;
    }
  }
}

static bool8 Blazin_DropTail(Blazin* p) {
  Coords32 c;
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBlazinTail((void*)p, &c);
  return TRUE;
}

// テイルフレイムの火の玉を 1 つ, 前方の n 番目の距離の床へ向けて撃つ
static bool8 Blazin_ShootTailFlameBall(Blazin* p, u8 n) {
  Coords32 c, t;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(40);
  if (!(p->flags & X_FLIP)) {
    t.x = -sBlazinTailFlameRanges[n];
  } else {
    t.x = sBlazinTailFlameRanges[n];
  }
  t.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  t.x += c.x;
  CreateBlazinTailFlameBall((Entity*)p, &c, &t);
  return TRUE;
}

// チェーンバーナーの炎を 1 つ, step 番目の向きから wave だけずらして撃つ
// 残差は角度の土台 (表 - 64) を lsls 24 して 0xC0 << 24 を足す 3 命令のみ, 原典の書き方が未特定
// 試済: + 192 / - 64 / 表を s8 / u8 キャスト各種 / 三項演算子 (Tier A-B), 表を引いて a に入れてから a -= 64 / a += 192 (88 命令), 表の宣言を s8 (値は -21..21) にする (87 命令), 未: Tier C
NON_MATCH static bool8 Blazin_ShootChainBurnerFlame(Blazin* p, u8 wave, u8 step) {
#ifdef NONMATCHING_C
  Coords32 c, d;
  u8 a;
  c.x = p->pos.x;
  c.y = p->pos.y;
  if (!(p->flags & X_FLIP)) {
    a = sBlazinChainBurnerAngles[step] + 192;
    if (step <= 6) {
      a += wave;
    } else {
      a -= wave;
    }
    c.x += sBlazinChainBurnerOffsets[step].x;
  } else {
    a = 64 - sBlazinChainBurnerAngles[step];
    if (step <= 6) {
      a -= wave;
    } else {
      a += wave;
    }
    c.x -= sBlazinChainBurnerOffsets[step].x;
  }
  c.y += sBlazinChainBurnerOffsets[step].y;
  d.x = SIN(a);
  d.y = COS(a);
  CreateBlazinChainBurnerFlame((Entity*)p, &c, &d);
  return TRUE;
#else
  INCFUNC("asm/func/Blazin_ShootChainBurnerFlame.inc");
#endif
}

// フィアスプリンクラーの火の玉を, 回っているフリルの outlet 番目の発射口から撃ち出す
static bool8 Blazin_CreateEXFireBall(Blazin* p, u8 outlet, u8 step, u32 delay) {
  Coords32 d, c;
  u8 a;
  BlazinProjectile* q;
  if (!(p->flags & X_FLIP)) {
    a = sBlazinFireballAngles[outlet] + step * 13;
  } else {
    a = sBlazinFireballAngles[outlet] - step * 13;
  }
  d.x = SIN(a);
  d.y = -COS(a);
  // FAKEMATCH(staged-store)
  c.x = 0;
  c.y = -PIXEL(28);
  c.x += Q8_MUL_FLOOR(d.x, PIXEL(24));
  c.y += Q8_MUL_FLOOR(d.y, PIXEL(24));
  c.x += p->pos.x;
  c.y += p->pos.y;
  q = CreateBlazinEXFireBall((Entity*)p, &c, &d, a + 128);
  if (q != NULL) {
    q->delay = delay;
  }
  return TRUE;
}

// フィアスプリンクラーの 5 つの発射口のうち, ゼロに一番近いものの番号を返す
static s32 Blazin_FindOutletNearZero(Blazin* p, u8 step) {
  Coords32 d, c;
  s32 dist, i;
  s32 nearest = 0;
  s32 min = 0x7FFFFFFF;
  for (i = 0; i < 5; i++) {
    u8 a = sBlazinFireballAngles[i] + step * 13;
    d.x = SIN(a);
    d.y = -COS(a);
    // FAKEMATCH(staged-store)
    c.x = 0;
    c.y = -PIXEL(28);
    c.x += Q8_MUL_FLOOR(d.x, PIXEL(24));
    c.y += Q8_MUL_FLOOR(d.y, PIXEL(24));
    c.x += p->pos.x;
    c.y += p->pos.y;
    d.x = pZero2->pos.x - c.x;
    d.y = pZero2->pos.y - c.y;
    dist = Sqrt((d.x >> 2) * (d.x >> 2) + (d.y >> 2) * (d.y >> 2)) * 4;
    if (dist < min) {
      min = dist;
      nearest = i;
    }
  }
  return nearest;
}

// 向いている方の斜め下へフリルブーメランを投げる
static BlazinProjectile* Blazin_ThrowFrillBoomerang(Blazin* p) {
  Coords32 d, c;
  u8 a = 84;
  if (!(p->flags & X_FLIP)) a = 172;
  d.x = SIN(a);
  d.y = -COS(a);
  c.x = p->pos.x;
  c.y = p->pos.y;
  c.y -= PIXEL(8);
  return CreateBlazinFrillBoomerang((Entity*)p, &c, &d);
}

// 今の技の次に出す技を返す, EX スキルを使えるときは EX スキルも順番に入る
static u16 Blazin_NextMode(Blazin* p, u32 mode, bool32 ex) {
  s32 i;
  if (ex == TRUE) {
    for (i = 0; i < 5; i++) {
      if (sBlazinAttackModes[i] == mode) return sBlazinAttackModes[(i + 1) % 5];
    }
  } else {
    for (i = 0; i < 4; i++) {
      if (sBlazinAttackModes[i] == mode) return sBlazinAttackModes[(i + 1) % 4];
    }
  }
}

s32 Blazin_GetDistanceZone(Blazin* p) {
  s32 zx = pZero2->pos.x;
  s32 sx = p->pos.x;
  s32 d = zx - sx;
  if (d <= 0) d = sx - zx;
  if (d < PIXEL(79)) return 0;
  if (d < PIXEL(143)) return 1;
  return 2;
}

static s32 Blazin_GetColumnX(Blazin* p, s32 n) {
  if (n == 0) return p->columnX[0];
  if (n == 1) return p->columnX[1];
  if (n == 2) return p->columnX[2];
  return p->columnX[3];
}

// 0x080403C4
static void Blazin_FaceZero(Blazin* p) {
  Entity* z = (Entity*)pZero2;
  if (z->pos.x > p->pos.x) {
    if (!(p->flags & X_FLIP)) {
      SET_FACING_2(p, TRUE);
    }
  } else {
    if (p->flags & X_FLIP) {
      SET_FACING_2(p, FALSE);
    }
  }
}

const HitboxDef gBlazinHitboxDefs[15] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(-18), PIXEL(36), PIXEL(38)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-17), PIXEL(34), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     range : {PIXEL(0), PIXEL(-18), PIXEL(36), PIXEL(38)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-23), PIXEL(26), PIXEL(42)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     range : {PIXEL(0), PIXEL(-24), PIXEL(28), PIXEL(45)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-8), PIXEL(-13), PIXEL(47), PIXEL(25)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     range : {PIXEL(-9), PIXEL(-14), PIXEL(49), PIXEL(27)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-21), PIXEL(34), PIXEL(45)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     range : {PIXEL(0), PIXEL(-22), PIXEL(36), PIXEL(47)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-3), PIXEL(-14), PIXEL(37), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     range : {PIXEL(-4), PIXEL(-15), PIXEL(39), PIXEL(30)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(-21), PIXEL(30), PIXEL(46)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 2,
     range : {PIXEL(2), PIXEL(-22), PIXEL(32), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-27), PIXEL(-27), PIXEL(26), PIXEL(13)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x07,
     remaining : 0,
     range : {PIXEL(-28), PIXEL(-28), PIXEL(28), PIXEL(15)},
     },
};  // 0x08361C68

const Coords32 gBlazinCoords[5] = {
    {PIXEL(0),  -PIXEL(32)},
    {PIXEL(12), -PIXEL(32)},
    {PIXEL(12), -PIXEL(32)},
    {PIXEL(18), -PIXEL(32)},
    {PIXEL(18), -PIXEL(32)},
};  // 0x08361DD0
