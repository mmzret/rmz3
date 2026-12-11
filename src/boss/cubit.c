#include "boss/cubit.h"

#include "boss.h"
#include "element.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef void (*CubitFunc)(Cubit*);
typedef bool32 (*CubitBoolFunc)(Cubit*);

static const HitboxDef sCubitHitboxDefs[];
static const Coords32 sCubitElementCoords[2];
static const Coords32 sCubitExplosionCoords[4];
static void Cubit_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);
static const u16 sCubitGroundModes[4];
static const u16 sCubitFloatingModes[3];

static u8 sCubitModes[2][1 + 16] = {
    {0x0B, 0x04, 0x04, 0x04, 0x04, 0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x07, 0x03, 0x03, 0x03, 0x03, 0x03},
    {0x10, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x05, 0x05, 0x05, 0x05, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08},
};

static u8 sCubitEXModes[2][1 + 16] = {
    {0x10, 0x04, 0x04, 0x04, 0x04, 0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x07, 0x09, 0x09, 0x09, 0x09, 0x09},
    {0x10, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x05, 0x05, 0x05, 0x05, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08},
};

// 0x080FEF7C, 使われていない
static u16 sCubit_080fef7c[6] = {4, 5, 6, 7, 8, 9};

// キュービットが炎に化けて散る 5 か所 (部屋の左上からの相対位置), このうち 1 つから再び姿を現す
static Coords32 sCubitWarpCoords[5] = {
    {0x1400, 0x3C00},
    {0x3100, 0x5E00},
    {0x6600, 0x1C00},
    {0x9B00, 0x5E00},
    {0xB800, 0x3C00},
};

static bool32 Cubit_IsFloating(Cubit* p);
static void Cubit_FaceZero(Cubit* p);
static u16 Cubit_NextMode(Cubit* p, u32 mode, bool32 rankAS);
Entity* CreateBossSlashedHalf(Entity*, Coords32*, MotionID, u8);
Entity* CreateCubitWarpFlames(Entity*, u8);
Entity* CreateCubitOnibi(Entity*);
Entity* CreateCubitFlameWheel(Entity*);
Entity* CreateCubitFlameRain1(Entity*, Coords32*, s32);
Entity* CreateCubitFlameRain2(Entity*, Coords32*, s32);

void Cubit_Init(Cubit* p);
void Cubit_Update(Cubit* p);
void Cubit_Die(Cubit* p);

const BossRoutine gCubitRoutine = {
    [ENTITY_INIT] = (void*)Cubit_Init,
    [ENTITY_UPDATE] = (void*)Cubit_Update,
    [ENTITY_DIE] = (void*)Cubit_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Cubit* Unused_CreateCubit(Coords32* c, u8 n) {
  Cubit* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_CUBIT);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static const CubitBoolFunc sCubitUpdates1[12];
static const CubitFunc sCubitUpdates2[12];
static const CubitFunc sCubitDeads[2];
static bool32 Cubit_ApplyElementHit(Cubit* p);

void Cubit_Init(Cubit* p) {
  s32 y, floor, right, left, w;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  ResetBossBody((void*)p, &sCubitHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Cubit_OnHit, &p->body);
  p->unk_b4 = 0;
  p->prevModes[0] = -1;
  p->prevModes[1] = p->prevModes[0];
  p->elfx = NULL;
  p->unk_b7 = 0;
  p->floating = FALSE;
  p->flame = NULL;
  y = p->pos.y - PIXEL(64);
  floor = Collision_FindFloorY(p->pos.x, y);
  p->pos.y = floor;
  p->arenaTop = floor - PIXEL(124);
  right = Collision_FindRightWallX(p->pos.x, floor - PIXEL(116));
  left = Collision_FindLeftWallX(p->pos.x, floor - PIXEL(116));
  p->arenaLeft = left;
  w = (right - left) / 3;
  p->columnX[0] = left + (w >> 1);
  p->columnX[1] = left + (w >> 1) + w;
  p->columnX[2] = left + (w >> 1) + w * 2;
  p->columnWidth = w;
  p->column = 0;
  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[1] = 0;
  Cubit_Update(p);
}

void Cubit_Update(Cubit* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    PlaySound(SE_CUBIT_DEATH);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[3] = 1;
    } else {
      p->mode[3] = 0;
    }
    Cubit_Die(p);
    return;
  }
  (sCubitUpdates1[p->mode[1]])(p);
  (sCubitUpdates2[p->mode[1]])(p);
  Cubit_ApplyElementHit(p);
}

void Cubit_Die(Cubit* p) { (sCubitDeads[p->mode[1]])(p); }

static void Cubit_Death0(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 30));
      UpdateSpriteAnimation(p);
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

// 撃破演出, 斬撃で倒されたら体が上下に分かれ, スクリプトの合図で爆発して消える
static void Cubit_Death1(Cubit* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 30));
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
        c.y -= PIXEL(33);
      } else {
        c.x += PIXEL(0);
        c.y -= PIXEL(33);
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
      CreateBossSlashedHalf((Entity*)p, &p->pos, MOTION(CM176_CUBIT, 28), (p->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 29));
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
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sCubitExplosionCoords[2]);
        } else {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sCubitExplosionCoords[3]);
        }
      } else {
        if (!(p->flags & X_FLIP)) {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sCubitExplosionCoords[0]);
        } else {
          p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sCubitExplosionCoords[1]);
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

bool32 FUN_08052b48(Cubit* p) { return TRUE; }

void Cubit_Mode0(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 2));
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

bool32 FUN_08052b98(Cubit* p) { return TRUE; }

static void Cubit_Transform(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      PlaySound(SE_CUBIT_TRANSFORM);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08052c30(Cubit* p) { return TRUE; }

void Cubit_Mode2(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 FUN_08052c78(Cubit* p) { return TRUE; }

// ゼロの方を向いて待ち, 浮いているかとランクで次の技を乱数で選ぶ (同じ技は 3 回続けない)
static void Cubit_Neutral(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->floating) {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 1));
        Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      } else {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 2));
        Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      }
      if (p->mode[3] == 0xFF) {
        p->work[2] = 1;
        p->mode[3] = 0x7F;
      } else {
        p->work[2] = 16;
      }
      p->work[3] = 0;
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = 0;
      UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->floating) {
        Cubit_FaceZero(p);
        p->work[3] += 4;
        p->pos.y = UNK_COORD(p)->y + (gSineTable[p->work[3]] << 2);
      } else {
        Cubit_FaceZero(p);
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] == 0) {
          u32 mode, idx;
          bool32 c;
          if (p->mode[3] == 0x7F && !(RANDOM(gRng) & 1)) {
            mode = 6;
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            if (p->prevModes[0] == p->prevModes[1]) {
              if ((gScore.total)->rank > RANK_B) {
                c = Cubit_IsFloating(p);
                idx = RANDOM(gRng) % sCubitEXModes[c][0];
                mode = sCubitEXModes[c][1 + idx];
                if (mode == p->prevModes[0]) mode = Cubit_NextMode(p, mode, TRUE);
                p->mode[1] = mode, p->mode[2] = 0;
              } else {
                c = Cubit_IsFloating(p);
                idx = RANDOM(gRng) % sCubitModes[c][0];
                mode = sCubitModes[c][1 + idx];
                if (mode == p->prevModes[0]) mode = Cubit_NextMode(p, mode, FALSE);
                p->mode[1] = mode, p->mode[2] = 0;
              }
            } else {
              if ((gScore.total)->rank > RANK_B) {
                c = Cubit_IsFloating(p);
                idx = RANDOM(gRng) % sCubitEXModes[c][0];
                mode = sCubitEXModes[c][1 + idx];
                p->mode[1] = mode, p->mode[2] = 0;
              } else {
                c = Cubit_IsFloating(p);
                idx = RANDOM(gRng) % sCubitModes[c][0];
                mode = sCubitModes[c][1 + idx];
                p->mode[1] = mode, p->mode[2] = 0;
              }
            }
          }
          p->mode[3] = 0;
          p->prevModes[1] = p->prevModes[0];
          p->prevModes[0] = mode;
        }
      }
      break;
    }
  }
}

bool32 FUN_08052f08(Cubit* p) { return TRUE; }

// 中央の列の上へ跳び上がり, そこから宙返りしてゼロのいる側 (端の列にいたら反対の端) の列へ跳んで着地する
static void Cubit_DoubleJump(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 tx, ty;
      p->column = 1;
      if (p->pos.x > p->columnX[1]) {
        if (p->pos.x > p->columnX[1] + (p->columnWidth >> 1)) p->column = 2;
      } else {
        if (p->pos.x < p->columnX[1] - (p->columnWidth >> 1)) p->column = 0;
      }
      tx = p->columnX[1];
      ty = p->pos.y - PIXEL(50);
      p->work[2] = 24;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((((p->work[2] + 1) >> 1) * p->work[2] * 72 - (ty - p->pos.y)) / p->work[2]);
      p->work[2]--;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->floating = TRUE;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 22));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += 72;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && VELOCITY(p)->y > 0) {
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 23));
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      s32 tx = 0;
      s32 floor;
      if (p->column == 0) {
        tx = p->columnX[2];
      } else if (p->column == 1) {
        if (pZero2->pos.x > p->columnX[1]) {
          tx = p->columnX[2];
        } else {
          tx = p->columnX[0];
        }
      } else if (p->column == 2) {
        tx = p->columnX[0];
      }
      floor = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->work[2] = 40;
      EnableSpriteAnimation_Affine(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 24));
      UNK_COORD(p)->x = 0;
      UNK_COORD(p)->y = 82;
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((((p->work[2] + 1) >> 1) * p->work[2] * 72 - (floor - p->pos.y)) / p->work[2]);
      p->work[2]--;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      if (VELOCITY(p)->x > 0) {
        SET_FACING_2(p, TRUE);
      } else {
        SET_FACING_2(p, FALSE);
      }
      PlaySound(SE_CUBIT_JUMP);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 25));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[3]);
      p->pos.y -= PIXEL(40);
      gElFxManager.delay = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      VELOCITY(p)->y += 72;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (IsSpriteAnimEnd(p)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
          s32 a;
          SET_FACING_2(p, !(p->flags & X_FLIP));
          a = (UNK_COORD(p)->x >> 4) & 0xFF;
          UNK_COORD(p)->x = (a > 127 ? 0xFF : 0xFE) - a;
          UNK_COORD(p)->x <<= 4;
          SetSpriteAnimation(p, MOTION(CM176_CUBIT, 31));
        } else {
          s32 a;
          SET_FACING_2(p, !(p->flags & X_FLIP));
          a = (UNK_COORD(p)->x >> 4) & 0xFF;
          UNK_COORD(p)->x = (a > 127 ? 0xFF : 0xFE) - a;
          UNK_COORD(p)->x <<= 4;
          SetSpriteAnimation(p, MOTION(CM176_CUBIT, 25));
        }
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x > 0) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
          UNK_COORD(p)->x -= UNK_COORD(p)->y;
        } else {
          UNK_COORD(p)->x += UNK_COORD(p)->y;
        }
      } else {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
          UNK_COORD(p)->x -= UNK_COORD(p)->y;
        } else {
          UNK_COORD(p)->x += UNK_COORD(p)->y;
        }
      }
      p->angle = UNK_COORD(p)->x >> 4;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      p->floating = FALSE;
      gElFxManager.delay = 4;
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 26));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(60));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 27));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_080533bc(Cubit* p) { return TRUE; }

void Cubit_Mode5(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 push;
      VELOCITY(p)->y += PIXEL(1) / 4;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      push = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (push != 0) {
        p->pos.y += push;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 20));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->floating = FALSE;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 nop_08053460(Cubit* p) { return TRUE; }

// 5 つの炎に化けて部屋に散り, 乱数で選んだ炎の位置から宙に浮いた姿で現れる
static void Cubit_FlameWarp(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->floating) {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 16));
        Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      } else {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 13));
        Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->floating) {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 17));
      } else {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 14));
      }
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[0]);
      p->work[2] = 65;
      p->work[3] = RANDOM(gRng) % 5;
      p->flame = CreateCubitWarpFlames((Entity*)p, p->work[3]);
      PlaySound(SE_CUBIT_ONIBI_CHARGE);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->motion.cmdIdx == 1 || p->motion.cmdIdx == 3 || p->motion.cmdIdx == 5 || p->motion.cmdIdx == 7 || p->motion.cmdIdx == 8) && p->motion.duration == 1) {
        PlaySound(SE_UNK_cb);
      }
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[0]);
      p->pos.x = p->arenaLeft + sCubitWarpCoords[p->work[3]].x;
      p->pos.y = p->arenaTop + sCubitWarpCoords[p->work[3]].y;
      p->work[3] = 0;
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->flame)->mode[2] > 6 && p->work[3] == 0) {
        p->work[3] = 1;
        Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[0]);
      }
      if ((p->flame)->mode[2] > 9) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      p->flame = NULL;
      p->flags |= DISPLAY;
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) SET_FACING_2(p, !(p->flags & X_FLIP));
      } else {
        if (p->flags & X_FLIP) SET_FACING_2(p, !(p->flags & X_FLIP));
      }
      p->floating = TRUE;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 17));
      p->work[2] = 52;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08053724(Cubit* p) { return TRUE; }

// 部屋の中央を背にして壁際まで飛び退き, 鬼火を 9 回投げる
static void Cubit_WispBarrage(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->pos.x > p->columnX[1]) {
        if (p->flags & X_FLIP) {
          p->mode[2]++;
        } else {
          p->mode[2] = 3;
        }
      } else {
        if (!(p->flags & X_FLIP)) {
          p->mode[2]++;
        } else {
          p->mode[2] = 3;
        }
      }
      break;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_FACING_2(p, !(p->flags & X_FLIP));
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      s32 n;
      if (!(p->flags & X_FLIP)) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(28), p->pos.y - PIXEL(8));
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(28), p->pos.y - PIXEL(8));
      }
      if (n != 0) {
        p->mode[2] = 10;
      } else {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = PIXEL(3);
      } else {
        VELOCITY(p)->x = -PIXEL(3);
      }
      VELOCITY(p)->y = -PIXEL(2);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      s32 n;
      VELOCITY(p)->y += PIXEL(1) / 4;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (!(p->flags & X_FLIP)) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(24), p->pos.y - PIXEL(8));
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(24), p->pos.y - PIXEL(8));
      }
      if (n != 0) p->pos.x += n;
      UpdateSpriteAnimation(p);
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n != 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2] = 3;
      }
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 13));
      p->work[2] = 9;
      p->work[3] = 4;
      PlaySound(SE_CUBIT_ONIBI_CHARGE);
      CreateCubitOnibi((Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 12: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 14));
      p->work[2] = 7;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = 9;
        p->mode[2]++;
      }
      break;
    }
    case 14: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 16: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 8));
      p->work[2]--;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 17: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 18: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 19: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 20: {
      if (p->work[2] != 0) {
        p->mode[2] = 14;
      } else {
        p->mode[2]++;
      }
      break;
    }
    case 21: {
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08053a08(Cubit* p) { return TRUE; }

// 背後の壁際まで滑って下がり, 火焔車を出して消えるまで待つ
static void Cubit_FlameWheel(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      if (pZero2->pos.x > p->columnX[1]) {
        if (!(p->flags & X_FLIP)) {
          p->mode[2]++;
        } else {
          p->mode[2] = 3;
        }
      } else {
        if (p->flags & X_FLIP) {
          p->mode[2]++;
        } else {
          p->mode[2] = 3;
        }
      }
      break;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_FACING_2(p, !(p->flags & X_FLIP));
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      s32 n;
      if (!(p->flags & X_FLIP)) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(28), p->pos.y - PIXEL(8));
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(28), p->pos.y - PIXEL(8));
      }
      if (n != 0) {
        p->mode[2] = 9;
      } else {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      if (!(p->flags & X_FLIP)) {
        UNK_COORD(p)->x = PIXEL(1) / 4;
      } else {
        UNK_COORD(p)->x = -PIXEL(1) / 4;
      }
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      s32 n;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (abs(VELOCITY(p)->x) > PIXEL(4)) {
        if (!(p->flags & X_FLIP)) {
          VELOCITY(p)->x = PIXEL(4);
        } else {
          VELOCITY(p)->x = -PIXEL(4);
        }
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (!(p->flags & X_FLIP)) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(36), p->pos.y - PIXEL(8));
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(36), p->pos.y - PIXEL(8));
      }
      if (n != 0) {
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.25));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 13));
      p->work[2] = 9;
      p->work[3] = 4;
      p->flame = CreateCubitFlameWheel((Entity*)p);
      PlaySound(SE_CUBIT_ONIBI_CHARGE);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 11: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 14));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      if ((p->flame)->mode[0] >= 2) {
        p->mode[2]++;
      }
      break;
    }
    case 13: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 1));
      p->work[2] = 14;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_08053d08(Cubit* p) { return TRUE; }

// EX 技, 今いる列の上へ跳んでから宙返りで部屋の中央に着地し, 炎の雨を 2 回降らせる
static void Cubit_FireRain(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 tx = p->columnX[1];
      s32 ty;
      if (p->pos.x > p->columnX[1]) {
        if (p->pos.x > p->columnX[1] + (p->columnWidth >> 1)) tx = p->columnX[2];
      } else {
        if (p->pos.x < p->columnX[1] - (p->columnWidth >> 1)) tx = p->columnX[0];
      }
      ty = p->pos.y - PIXEL(50);
      p->work[2] = 24;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((((p->work[2] + 1) >> 1) * p->work[2] * 72 - (ty - p->pos.y)) / p->work[2]);
      p->work[2]--;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->floating = TRUE;
      PlaySound(SE_CUBIT_JUMP);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 22));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += 72;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && VELOCITY(p)->y > 0) {
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 23));
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      s32 tx = p->columnX[1];
      s32 floor = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->work[2] = 40;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((((p->work[2] + 1) >> 1) * p->work[2] * 72 - (floor - p->pos.y)) / p->work[2]);
      p->work[2]--;
      EnableSpriteAnimation_Affine(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 24));
      UNK_COORD(p)->x = 0;
      UNK_COORD(p)->y = 164;
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      if (VELOCITY(p)->x > 0) {
        SET_FACING_2(p, TRUE);
      } else if (VELOCITY(p)->x < 0) {
        SET_FACING_2(p, FALSE);
      }
      PlaySound(SE_CUBIT_JUMP);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 25));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[3]);
      p->pos.y -= PIXEL(40);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      VELOCITY(p)->y += 72;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (IsSpriteAnimEnd(p)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
          s32 a;
          SET_FACING_2(p, !(p->flags & X_FLIP));
          a = (UNK_COORD(p)->x >> 4) & 0xFF;
          UNK_COORD(p)->x = (a > 127 ? 0xFF : 0xFE) - a;
          UNK_COORD(p)->x <<= 4;
          SetSpriteAnimation(p, MOTION(CM176_CUBIT, 31));
        } else {
          s32 a;
          SET_FACING_2(p, !(p->flags & X_FLIP));
          a = (UNK_COORD(p)->x >> 4) & 0xFF;
          UNK_COORD(p)->x = (a > 127 ? 0xFF : 0xFE) - a;
          UNK_COORD(p)->x <<= 4;
          SetSpriteAnimation(p, MOTION(CM176_CUBIT, 25));
        }
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x > 0) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
          UNK_COORD(p)->x -= UNK_COORD(p)->y;
        } else {
          UNK_COORD(p)->x += UNK_COORD(p)->y;
        }
      } else {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
          UNK_COORD(p)->x -= UNK_COORD(p)->y;
        } else {
          UNK_COORD(p)->x += UNK_COORD(p)->y;
        }
      }
      p->angle = UNK_COORD(p)->x >> 4;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      p->floating = FALSE;
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 26));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(60));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 27));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 12: {
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 14: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 10));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->work[2] = 8;
      PlaySound(SE_CUBIT_FLAME_RAIN);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 16: {
      Coords32 c;
      s32 i;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 11));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(66);
      for (i = 0; i < 4; i++) {
        CreateCubitFlameRain1((Entity*)p, &c, i);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 17: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 18: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 12));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 19: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 2));
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      Coords32 c;
      s32 i;
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 11));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(66);
      for (i = 0; i < 2; i++) {
        CreateCubitFlameRain2((Entity*)p, &c, i);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 24: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 12));
      Hitbox_SetDefs(&p->body, &sCubitHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 26: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 2));
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 27: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_080542c8(Cubit* p) { return TRUE; }

void Cubit_Mode10(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      PlaySound(SE_CUBIT_DAMAGE);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 30));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0xFF;
  }
}

bool32 FUN_0805433c(Cubit* p) { return TRUE; }

// リコイルロッドで叩かれてゼロと反対側へ吹き飛び, 床に着いて 40 フレームたったら待機に戻る
static void Cubit_KnockBackDamage(Cubit* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      PlaySound(SE_CUBIT_DAMAGE);
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 30));
      if (pZero2->pos.x > p->pos.x) {
        VELOCITY(p)->x = -PIXEL(2);
        SET_FACING_2(p, TRUE);
      } else {
        VELOCITY(p)->x = PIXEL(2);
        SET_FACING_2(p, FALSE);
      }
      p->flags |= DISPLAY;
      p->elfx = NULL;
      p->work[2] = 40;
      p->work[3] = 0;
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
        n = Collision_PushOutLeft(p->pos.x + PIXEL(28), p->pos.y - PIXEL(12));
        if (n != 0) p->pos.x += n;
      }
      if (VELOCITY(p)->x < 0) {
        n = Collision_PushOutRight(p->pos.x - PIXEL(28), p->pos.y - PIXEL(12));
        if (n != 0) p->pos.x += n;
      }
      n = Collision_PushOutUp(p->pos.x, p->pos.y - PIXEL(4));
      if (n != 0) {
        p->work[3] = 1;
        p->pos.y += n;
      }
      if (p->work[2] != 0) p->work[2]--;
      if ((p->work[2] == 0) && (p->work[3] == 1)) {
        p->pos.y -= PIXEL(4);
        p->floating = FALSE;
        p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0xFF;
      }
      break;
    }
  }
}

// 属性攻撃を受けたら属性エフェクトを出す
static bool32 Cubit_ApplyElementHit(Cubit* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 25)) {
      if (p->mode[1] == 4 && p->mode[2] != 6) {
        p->elfx = Element_ApplyEffect(22, (HitboxEntity*)p, &sCubitElementCoords[1]);
      }
    } else {
      p->elfx = Element_ApplyEffect(22, (HitboxEntity*)p, &sCubitElementCoords[0]);
    }
    if (p->elfx != NULL) {
      p->elfx = NULL;
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, リコイルロッドで叩かれたらノックバックさせる
static void Cubit_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    Cubit* p = (Cubit*)body->owner;
    Entity* q = (body->opponent)->owner;
    if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      if (VELOCITY(q)->x < 0) {
        p->work[1] = 0xFF;
      } else {
        p->work[1] = 0xFE;
      }
    }
  }
  def = (body->opponent)->hitDef;
  if ((body->hitDef)->kind != HITBOX_GUARD && (body->hitDef)->layer.noDamage != 0xFFFFFFFF && (def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    Cubit* p = (Cubit*)body->owner;
    if (!(p->mode[1] == 10 || p->mode[1] == 11)) {
      p->mode[1] = 11, p->mode[2] = 0;
    }
  }
}

// 今の行動の次に出す行動を地上と空中それぞれの順番表から引く, A/S ランクなら EX 技も順番に入る
static u16 Cubit_NextMode(Cubit* p, u32 mode, bool32 rankAS) {
  s32 i;
  if (p->floating) {
    if (rankAS == 1) {
      for (i = 0; i < 3; i++) {
        if (sCubitFloatingModes[i] == mode) {
          return sCubitFloatingModes[(i + 1) % 3];
        }
      }
    } else {
      for (i = 0; i < 3; i++) {
        if (sCubitFloatingModes[i] == mode) {
          return sCubitFloatingModes[(i + 1) % 3];
        }
      }
    }
  } else {
    if (rankAS == 1) {
      for (i = 0; i < 4; i++) {
        if (sCubitGroundModes[i] == mode) {
          return sCubitGroundModes[(i + 1) % 4];
        }
      }
    } else {
      for (i = 0; i < 4; i++) {
        if (sCubitGroundModes[i] == mode) {
          return sCubitGroundModes[(i + 1) % 3];
        }
      }
    }
  }
}

static bool32 Cubit_IsFloating(Cubit* p) {
  if (p->floating) {
    return TRUE;
  }
  return FALSE;
}

// ゼロのいる側を向いていなければ振り向きアニメを再生し, 終わったら向きを反転する
static void Cubit_FaceZero(Cubit* p) {
  if (((p->spriteID << 8) | p->motion.id) == MOTION(CM176_CUBIT, 3)) {
    if (IsSpriteAnimEnd(p)) {
      if ((p->flags & X_FLIP) == 0) {
        SET_FACING_2(p, TRUE);
      } else {
        SET_FACING_2(p, FALSE);
      }
      if (p->floating) {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 1));
      } else {
        SetSpriteAnimation(p, MOTION(CM176_CUBIT, 2));
      }
    }
  } else if (pZero2->pos.x > p->pos.x) {
    if (!(p->flags & X_FLIP)) {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 3));
    }
  } else if (p->flags & X_FLIP) {
    SetSpriteAnimation(p, MOTION(CM176_CUBIT, 3));
  }
}

static const CubitBoolFunc sCubitUpdates1[12] = {
    FUN_08052b48,
    FUN_08052b98,
    FUN_08052c30,
    FUN_08052c78,
    FUN_08052f08,
    FUN_080533bc,
    nop_08053460,
    FUN_08053724,
    FUN_08053a08,
    FUN_08053d08,
    FUN_080542c8,
    FUN_0805433c,
};

static void Cubit_Transform(Cubit* p);
static void Cubit_Neutral(Cubit* p);
static void Cubit_DoubleJump(Cubit* p);
static void Cubit_FlameWarp(Cubit* p);
static void Cubit_WispBarrage(Cubit* p);
static void Cubit_FlameWheel(Cubit* p);
static void Cubit_FireRain(Cubit* p);
static void Cubit_KnockBackDamage(Cubit* p);

static const CubitFunc sCubitUpdates2[12] = {
    Cubit_Mode0,
    Cubit_Transform,
    Cubit_Mode2,
    Cubit_Neutral,
    Cubit_DoubleJump,
    Cubit_Mode5,
    Cubit_FlameWarp,
    Cubit_WispBarrage,
    Cubit_FlameWheel,
    Cubit_FireRain,
    Cubit_Mode10,
    Cubit_KnockBackDamage,
};

static void Cubit_Death0(Cubit* p);
static void Cubit_Death1(Cubit* p);

static const CubitFunc sCubitDeads[2] = {
    Cubit_Death0,
    Cubit_Death1,
};

static const HitboxDef sCubitHitboxDefs[6] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(18), PIXEL(36), PIXEL(38)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(23), PIXEL(26), PIXEL(48)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(23), PIXEL(26), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(13), PIXEL(26), PIXEL(48)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(0), PIXEL(13), PIXEL(26), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(30), PIXEL(40), PIXEL(60)},
     },
};  // 0x083639D8

static const Coords32 sCubitElementCoords[2] = {
    {PIXEL(0), -PIXEL(24)},
    {PIXEL(0), PIXEL(10) },
};

static const Coords32 sCubitExplosionCoords[4] = {
    {PIXEL(6),  -PIXEL(33)},
    {PIXEL(6),  -PIXEL(33)},
    {PIXEL(10), -PIXEL(33)},
    {PIXEL(10), -PIXEL(33)},
};

static const u16 sCubitGroundModes[4] = {4, 6, 7, 9};  // 0x08363A98

static const u16 sCubitFloatingModes[3] = {5, 6, 8};
