#include "boss.h"
#include "element.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef struct Hellbat {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4;          // 0xB4
  s8 lastModes[2];    // 0xB5, 直前の 2 回の技
  u8 unk_b7;          // 0xB7
  Coords32 home;      // 0xB8, 床に降ろした最初の位置
  Entity* elfx;       // 0xC0, Element FX
  u8 unk_c4[12];      // 0xC4
  s32 leftWallX;      // 0xD0, 部屋の左の壁の x
  s32 floorY;         // 0xD4, 部屋の床の y
  u8 unk_d8[12];      // 0xD8
} Hellbat;
static_assert(sizeof(Hellbat) == sizeof(Boss));

#ifdef NONMATCHING_C
// a と b の差の絶対値, Hellbat_EchoWave と Hellbat_LaserCreeper の下書きで使う
static inline s32 AbsDiff(s32 a, s32 b) { return ((a - b) > 0) ? (a - b) : (b - a); }
#endif

typedef void (*HellbatFunc)(Hellbat*);
typedef bool32 (*HellbatBoolFunc)(Hellbat*);

static const HitboxDef sHellbatHitboxDefs[];
static const Coords32 sHellbatExplosionCoords[2];
static const Coords32 sHellbatElementCoord;

Entity* CreateHellbatBat(Entity*, Coords32*, u8, u8);
Entity* CreateBossSlashedHalf(Entity*, Coords32*, MotionID, u8);
Entity* CreateHellbatThunderBall(Entity*, Coords32*, u8);
Entity* CreateHellbatEchoWave(Entity*, Coords32*, u8);
Entity* CreateHellbatCreeperBall(Entity*, Coords32*, u8);
Entity* CreateHellbatElectricBeam(Entity*, Coords32*, u8, u8);

static bool32 Hellbat_ApplyElementHit(Hellbat* p);

static void Hellbat_Init(Hellbat* p);
static void Hellbat_Update(Hellbat* p);
static void Hellbat_Die(Hellbat* p);
static void Hellbat_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

const BossRoutine gHellbatRoutine = {
    [ENTITY_INIT] = (BossFunc)Hellbat_Init,
    [ENTITY_UPDATE] = (BossFunc)Hellbat_Update,
    [ENTITY_DIE] = (BossFunc)Hellbat_Die,
    [ENTITY_DISAPPEAR] = (BossFunc)DeleteBoss,
    [ENTITY_EXIT] = (BossFunc)DeleteEntity,
};

Hellbat* CreateHellbat(Coords32* c, u8 n) {
  Hellbat* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_HELLBAT);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Hellbat_Init(Hellbat* p) {
  s32 y;
  EnableSpriteAnimation_Normal(p);
  p->angle = 0;
  (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
  SetSpriteTableChara(p);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  ResetBossBody((void*)p, &sHellbatHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Hellbat_OnHit, &p->body);
  p->unk_b4 = 0;
  p->lastModes[0] = -1;
  p->lastModes[1] = p->lastModes[0];
  p->elfx = NULL;
  p->unk_b7 = 0;
  p->pos.y = p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  y = CAM->pos.y - PIXEL(80);
  p->leftWallX = Collision_FindLeftWallX(p->pos.x, y);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->pos.y += PIXEL(4);
  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[1] = 0;
  Hellbat_Update(p);
}

static bool32 nop_0804b520(Hellbat* p);
static bool32 nop_0804b56c(Hellbat* p);
static bool32 nop_0804b5e8(Hellbat* p);
static bool32 nop_0804b6b4(Hellbat* _);
static bool32 nop_0804b900(Hellbat* p);
static bool32 nop_0804ba40(Hellbat* p);
static bool32 nop_0804bcf4(Hellbat* p);
static bool32 nop_0804bee0(Hellbat* p);
static bool32 nop_0804c220(Hellbat* p);
static bool32 nop_0804c554(Hellbat* p);
static bool32 nop_0804c9ec(Hellbat* p);
static bool32 nop_0804caa0(Hellbat* p);

static void Hellbat_Mode0(Hellbat* p);
static void Hellbat_Mode1(Hellbat* p);
static void Hellbat_Mode2(Hellbat* p);
static void Hellbat_Neutral(Hellbat* p);
static void Hellbat_Swoop(Hellbat* p);
static void Hellbat_Teleport(Hellbat* p);
static void Hellbat_BatShower(Hellbat* p);
static void Hellbat_EchoWave(Hellbat* p);
static void Hellbat_ThunderReverb(Hellbat* p);
static void Hellbat_LaserCreeper(Hellbat* p);
static void Hellbat_Damage(Hellbat* p);
static void Hellbat_KnockBackDamage(Hellbat* p);

static void Hellbat_Update(Hellbat* p) {
  static const HellbatBoolFunc sHellbatUpdates1[12] = {
      nop_0804b520,
      nop_0804b56c,
      nop_0804b5e8,
      nop_0804b6b4,
      nop_0804b900,
      nop_0804ba40,
      nop_0804bcf4,
      nop_0804bee0,
      nop_0804c220,
      nop_0804c554,
      nop_0804c9ec,
      nop_0804caa0,
  };

  static const HellbatFunc sHellbatUpdates2[12] = {
      Hellbat_Mode0,
      Hellbat_Mode1,
      Hellbat_Mode2,
      Hellbat_Neutral,
      Hellbat_Swoop,
      Hellbat_Teleport,
      Hellbat_BatShower,
      Hellbat_EchoWave,
      Hellbat_ThunderReverb,
      Hellbat_LaserCreeper,
      Hellbat_Damage,
      Hellbat_KnockBackDamage,
  };

  if (((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) {
    if (!(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      SET_BOSS_ROUTINE(p, ENTITY_DIE);
      PlaySound(SE_HELLBAT_DEATH);
      if ((p->body).status & BODY_STATUS_SLASHED) {
        p->mode[3] = 1;
      } else {
        p->mode[3] = 0;
      }
      Hellbat_Die(p);
      return;
    }
  }

  (sHellbatUpdates1[p->mode[1]])(p);
  Hellbat_ApplyElementHit(p);
  (sHellbatUpdates2[p->mode[1]])(p);
}

static void Hellbat_Death0(Hellbat* p);
static void Hellbat_Death1(Hellbat* p);

static void Hellbat_Die(Hellbat* p) {
  static const HellbatFunc sHellbatDeads[2] = {
      Hellbat_Death0,
      Hellbat_Death1,
  };
  (sHellbatDeads[p->mode[1]])(p);
}

static void Hellbat_Death0(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->flags |= DISPLAY;
      if (p->flags & Y_FLIP) {
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        p->pos.y += PIXEL(57);
      }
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
static void Hellbat_Death1(Hellbat* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 11));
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
      CreateBossSlashedHalf((Entity*)p, &p->pos, MOTION(CM168_HELLBAT, 13), (p->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 12));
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
      p->work[2] = 60;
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
      if (!(p->flags & X_FLIP)) {
        p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sHellbatExplosionCoords[0]);
      } else {
        p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sHellbatExplosionCoords[1]);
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
      p->work[2] = 60;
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

static bool32 nop_0804b520(Hellbat* p) { return TRUE; }

static void Hellbat_Mode0(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 0));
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

static bool32 nop_0804b56c(Hellbat* p) { return TRUE; }

static void Hellbat_Mode1(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 8));
      PlaySound(SE_HELLBAT_PREBATTLE);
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
      UpdateSpriteAnimation(p);
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0804b5e8(Hellbat* p) { return TRUE; }

static void Hellbat_Mode2(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 1));
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }

    case 2: {
      s32 y = p->floorY - PIXEL(72);
      p->pos.y += (((y - p->pos.y)) << 5) >> 8;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2]) == 0) {
        p->mode[2]++;
      }
      break;
    }

    case 3: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && !(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }

    default: {
    }
  }
}

static bool32 nop_0804b6b4(Hellbat* _) { return TRUE; }

// 080fee98, ゼロが近いか遠いか (Hellbat_IsFarAway) ごとの技の候補, 先頭は候補の数
static u8 sHellbatModes[2][1 + 16] = {
    {0x0C, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x07, 0x03, 0x03, 0x03, 0x03},
    {0x0D, 0x04, 0x04, 0x04, 0x08, 0x05, 0x05, 0x06, 0x06, 0x07, 0x07, 0x08, 0x08, 0x08, 0x03, 0x03, 0x03},
};

// 080feeba, A ランク以上のときの sHellbatModes
static u8 sHellbatEXModes[2][1 + 16] = {
    {0x10, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x07, 0x09, 0x09, 0x09, 0x09},
    {0x10, 0x04, 0x04, 0x04, 0x08, 0x05, 0x05, 0x06, 0x06, 0x07, 0x07, 0x08, 0x08, 0x08, 0x09, 0x09, 0x09},
};

// 080feedc
static u16 sHellbatAttackModes[6] = {0x4, 0x5, 0x6, 0x7, 0x8, 0x9};

u16 Hellbat_NextMode(Hellbat* _, u32 a, bool32 rankAS);
bool32 Hellbat_IsFarAway(Hellbat* p);
void Hellbat_FaceZero(Hellbat* p);

// 床から 72 ピクセルの高さまで降りて待ち, ゼロとの距離に応じて次の技を選ぶ, 同じ技は 3 回続けない
static void Hellbat_Neutral(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      p->angle = 0;
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 4));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
      p->work[3] = 23;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 y = p->floorY - PIXEL(72);
      p->pos.y += Q8_MUL_FLOOR(y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if ((((y - p->pos.y) > 0) ? (y - p->pos.y) : (p->pos.y - y)) < PIXEL(4)) p->mode[2]++;
      break;
    }
    case 2: {
      Hellbat_FaceZero(p);
      UpdateSpriteAnimation(p);
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        u32 mode, idx;
        s32 far;
        if (p->lastModes[0] == p->lastModes[1]) {
          if ((gScore.total)->rank > RANK_B) {
            far = Hellbat_IsFarAway(p);
            idx = RANDOM(gRng) % sHellbatEXModes[far][0];
            mode = sHellbatEXModes[far][1 + idx];
            if (mode == p->lastModes[0]) mode = Hellbat_NextMode(p, mode, TRUE);
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            far = Hellbat_IsFarAway(p);
            idx = RANDOM(gRng) % sHellbatModes[far][0];
            mode = sHellbatModes[far][1 + idx];
            if (mode == p->lastModes[0]) mode = Hellbat_NextMode(p, mode, FALSE);
            p->mode[1] = mode, p->mode[2] = 0;
          }
        } else {
          if ((gScore.total)->rank > RANK_B) {
            far = Hellbat_IsFarAway(p);
            idx = RANDOM(gRng) % sHellbatEXModes[far][0];
            mode = sHellbatEXModes[far][1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            far = Hellbat_IsFarAway(p);
            idx = RANDOM(gRng) % sHellbatModes[far][0];
            mode = sHellbatModes[far][1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          }
        }
        p->lastModes[1] = p->lastModes[0];
        p->lastModes[0] = mode;
      }
      break;
    }
  }
}

static bool32 nop_0804b900(Hellbat* p) { return TRUE; }

// ゼロのいる側へ下に弧を描いて 128 ピクセル飛び移り, 部屋の端に近ければ姿を消す
static void Hellbat_Swoop(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 x;
      if (p->pos.x < pZero2->pos.x) {
        x = p->pos.x + PIXEL(128);
        SET_FACING_2(p, TRUE);
      } else {
        x = p->pos.x - PIXEL(128);
        SET_FACING_2(p, FALSE);
      }
      p->work[2] = 60;
      VELOCITY(p)->x = (x - p->pos.x) / p->work[2];
      VELOCITY(p)->y = (18 * 60 * 60 / 2) / p->work[2];
      p->work[2]--;
      p->work[3] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[3] == 0) || (--p->work[3] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 5));
      PlaySound(MUS_DUMMY);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y -= 18;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 4: {
      if ((p->pos.x < p->leftWallX + PIXEL(48)) || (p->pos.x > p->leftWallX + PIXEL(224))) {
        p->mode[1] = 5, p->mode[2] = 0;
      } else {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 nop_0804ba40(Hellbat* p) { return TRUE; }

// 笑いながら点滅して姿を消し, 部屋の 5 か所のどこかにゼロの方を向いて現れる
static void Hellbat_Teleport(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 15));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[21]);
      VELOCITY(p)->x = p->pos.x;
      p->work[2] = 20;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[0]);
          PlaySound(SE_HELLBAT_DISAPPEAR);
          p->work[2] = 10;
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      if (p->work[2] & 1) {
        p->pos.x = VELOCITY(p)->x + (p->work[2] >> 2) * PIXEL(1);
      } else {
        p->pos.x = VELOCITY(p)->x - (p->work[2] >> 2) * PIXEL(1);
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] >= 40) || (++p->work[2] >= 40)) {
        p->work[2] = 48;
        p->flags &= ~DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 5: {
      s32 x = (RANDOM(gRng) % 5) * PIXEL(56) + p->leftWallX + PIXEL(48);
      p->pos.x = UNK_COORD(p)->x = x;
      p->pos.y = p->floorY - PIXEL(72);
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) {
          SET_FACING_2(p, TRUE);
        }
      } else {
        if (p->flags & X_FLIP) {
          SET_FACING_2(p, FALSE);
        }
      }
      p->mode[2]++;
      break;
    }
    case 6: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 16));
      PlaySound(MUS_DUMMY);
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        p->pos.x = UNK_COORD(p)->x + (p->work[2] >> 1) * PIXEL(1);
      } else {
        p->pos.x = UNK_COORD(p)->x - (p->work[2] >> 1) * PIXEL(1);
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
        p->pos.x = UNK_COORD(p)->x;
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0804bcf4(Hellbat* p) { return TRUE; }

// バットショワー, 少し降りてから翼を開き, 小さなコウモリを 16 匹放つ
static void Hellbat_BatShower(Hellbat* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      p->work[2] = 40;
      p->work[3] = 0;
      UNK_COORD(p)->y = p->pos.y + PIXEL(48);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_HELLBAT_BAT_SHOWER);
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 17));
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      if (((p->motion).cmdIdx == 3) && (p->work[3] == 0)) {
        p->work[3] = 1;
        Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[6]);
      }
      if (IsSpriteAnimEnd(p)) {
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          p->work[2] = 6;
          p->work[3] = 16;
          p->mode[2]++;
        }
      }
      break;
    }
    case 4: {
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        if (!(p->flags & X_FLIP)) {
          c.x -= PIXEL(24);
        } else {
          c.x += PIXEL(24);
        }
        c.y -= PIXEL(32);
        CreateHellbatBat((Entity*)p, &c, RANDOM(gRng) & 3, RANDOM(gRng) & 3);
        p->work[2] = 6;
        if (--p->work[3] == 0) p->mode[2]++;
      }
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 18));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0804bee0(Hellbat* p) { return TRUE; }

// エコーウェーブ, 姿を消してゼロに一番近い 3 か所のどこかに現れ, 翼を広げて電撃を 6 方向に放つ
// 残差は case 5 で leftWallX の番地を pZero2 より先に計算する順の 1 か所のみ, 命令数は一致
// 試済 (7 回): 目標 x の一時変数, 宣言順, left のローカル化, 差の一時変数, 差の絶対値の inline 関数 (AbsDiff, 一番近い), 未: Tier C の残り
// 一致済みの Volteel_LeapFromWall と同じ d = a - b; if (d <= 0) d = b - a; の形 (元の命令も subs, cmp #0, bgt, subs の並び) にすると, やはり (left + C) - zx に畳まれて 350 命令
// 差の絶対値をマクロにすると left - (zx - C) が (left + C) - zx に畳まれる, AbsDiff の引数を入れ替える / 結果を変数に受けても leftWallX の読み込みは早いまま (原典は番地だけ先に作って読み込みは引き算の直前)
NON_MATCH static void Hellbat_EchoWave(Hellbat* p) {
#ifdef NONMATCHING_C
  Coords32 c;
  s32 dist[3];
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 15));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[21]);
      VELOCITY(p)->x = p->pos.x;
      p->work[2] = 20;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[0]);
          PlaySound(SE_HELLBAT_DISAPPEAR);
          p->work[2] = 10;
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      if (p->work[2] & 1) {
        p->pos.x = VELOCITY(p)->x + (p->work[2] >> 2) * PIXEL(1);
      } else {
        p->pos.x = VELOCITY(p)->x - (p->work[2] >> 2) * PIXEL(1);
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] >= 40) || (++p->work[2] >= 40)) {
        p->work[2] = 48;
        p->flags &= ~DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 5: {
      u32 idx;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 16));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      dist[0] = AbsDiff(p->leftWallX, pZero2->pos.x - PIXEL(112));
      dist[1] = AbsDiff(p->leftWallX, pZero2->pos.x - PIXEL(176));
      dist[2] = AbsDiff(p->leftWallX, pZero2->pos.x - PIXEL(240));
      if (dist[0] < dist[1]) {
        idx = 2;
        if (dist[0] < dist[2]) idx = 0;
      } else {
        idx = 2;
        if (dist[1] < dist[2]) idx = 1;
      }
      if (idx == 0) {
        UNK_COORD(p)->x = p->leftWallX + PIXEL(112);
      } else if (idx == 1) {
        UNK_COORD(p)->x = p->leftWallX + PIXEL(176);
      } else {
        UNK_COORD(p)->x = p->leftWallX + PIXEL(240);
      }
      p->pos.x = UNK_COORD(p)->x;
      p->pos.y = p->floorY - PIXEL(50);
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) {
          SET_FACING_2(p, TRUE);
        }
      } else {
        if (p->flags & X_FLIP) {
          SET_FACING_2(p, FALSE);
        }
      }
      p->mode[2]++;
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 9));
      PlaySound(SE_HELLBAT_ECHO_WAVE);
      p->work[2] = 30;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (((p->motion).cmdIdx == 4) && (p->work[3] == 0)) {
        p->work[3] = 1;
        Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[13]);
      }
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 9: {
      s32 i;
      for (i = 0; i < 6; i++) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(42);
        CreateHellbatEchoWave((Entity*)p, &c, i);
      }
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 11: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 10));
      p->work[2] = 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 13: {
      p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
#else
  INCFUNC("asm/func/Hellbat_EchoWave.inc");
#endif
}

static bool32 nop_0804c220(Hellbat* p) { return TRUE; }

// サンダーリバーブ, 床に降りて雷の玉を 3 つの高さのどれかから 4 回撃ち, 元の高さへ戻る
static void Hellbat_ThunderReverb(Hellbat* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 2));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n != 0) {
        p->pos.y = p->pos.y + n + PIXEL(4);
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 3));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      p->work[3] = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 19));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      if ((p->motion).cmdIdx == 5) {
        if ((p->motion).duration == 1) {
          u32 n;
          Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[6]);
          c.x = p->pos.x;
          c.y = p->pos.y;
          n = RANDOM(gRng) % 3;
          if (n == 0) {
            c.y -= PIXEL(8);
            if (!(p->flags & X_FLIP)) {
              c.x -= PIXEL(40);
            } else {
              c.x += PIXEL(40);
            }
          } else if (n == 1) {
            c.y -= PIXEL(32);
            if (!(p->flags & X_FLIP)) {
              c.x -= PIXEL(40);
            } else {
              c.x += PIXEL(40);
            }
          } else {
            c.y -= PIXEL(48);
            if (!(p->flags & X_FLIP)) {
              c.x -= PIXEL(40);
            } else {
              c.x += PIXEL(40);
            }
          }
          CreateHellbatThunderBall((Entity*)p, &c, n);
          PlaySound(SE_HELLBAT_THUNDER_REVERB);
        }
      }
      break;
    }
    case 7: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
        if (--p->work[3] == 0) {
          p->mode[2]++;
        } else {
          p->mode[2] = 5;
        }
      }
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 20));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      }
      break;
    }
    case 11: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 1));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      s32 y = p->floorY - PIXEL(72);
      p->pos.y += Q8_MUL_FLOOR(y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if ((((y - p->pos.y) > 0) ? (y - p->pos.y) : (p->pos.y - y)) < PIXEL(4)) p->mode[2]++;
      break;
    }
    case 13: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 2));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0804c554(Hellbat* p) { return TRUE; }

// EX スキルのレーザークリーパー, 天井にぶら下がって 3 か所を飛び移り, ゼロから一番遠い場所から雷を落として床を這う玉を撃つ
// 残差は case 7 のレジスタ割り当てのみ (原典は leftWallX の番地を先に作って r7 に置く), 命令数は一致
// 試済 (7 回): 目標 x の一時変数, leftWallX へのポインタ, 宣言順, 列の選び方 3 通り, AbsDiff (一番近い), left のローカル化, 未: Tier C の残り
NON_MATCH static void Hellbat_LaserCreeper(Hellbat* p) {
#ifdef NONMATCHING_C
  s32 xs[3];
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 15));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[21]);
      VELOCITY(p)->x = p->pos.x;
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[0]);
          PlaySound(SE_HELLBAT_DISAPPEAR);
          p->work[2] = 10;
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      if (p->work[2] & 1) {
        p->pos.x = VELOCITY(p)->x + (p->work[2] >> 2) * PIXEL(1);
      } else {
        p->pos.x = VELOCITY(p)->x - (p->work[2] >> 2) * PIXEL(1);
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] >= 40) || (++p->work[2] >= 40)) {
        p->work[2] = 48;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 3));
      PlaySound(SE_HELLBAT_EX_VOICE);
      p->pos.y = p->floorY - PIXEL(142);
      p->work[3] = 0;
      p->work[2] = 20;
      SET_SPRITE_YFLIP(p->spr, TRUE);
      p->flags |= Y_FLIP;
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 48;
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      p->flags |= DISPLAY;
      UpdateSpriteAnimation(p);
      xs[0] = p->leftWallX + PIXEL(112);
      xs[1] = p->leftWallX + PIXEL(176);
      xs[2] = p->leftWallX + PIXEL(240);
      p->work[3]++;
      p->pos.x = xs[p->work[3] % 3];
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[3] = 3;
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      u32 idx;
      xs[0] = AbsDiff(p->leftWallX, pZero2->pos.x - PIXEL(112));
      xs[1] = AbsDiff(p->leftWallX, pZero2->pos.x - PIXEL(176));
      xs[2] = AbsDiff(p->leftWallX, pZero2->pos.x - PIXEL(240));
      if (xs[0] > xs[1]) {
        if (xs[0] > xs[2]) {
          idx = 0;
        } else {
          idx = 2;
          if (xs[1] > xs[2]) idx = 1;
        }
      } else {
        idx = 2;
        if (xs[1] > xs[2]) idx = 1;
      }
      if (idx == 0) {
        UNK_COORD(p)->x = p->leftWallX + PIXEL(112);
      } else if (idx == 1) {
        UNK_COORD(p)->x = p->leftWallX + PIXEL(176);
      } else {
        UNK_COORD(p)->x = p->leftWallX + PIXEL(240);
      }
      p->pos.x = UNK_COORD(p)->x;
      p->work[2] = 30;
      CreateHellbatElectricBeam((Entity*)p, &p->pos, 0, 0);
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[25]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 9: {
      c.x = p->pos.x;
      c.y = p->pos.y + PIXEL(46);
      CreateHellbatCreeperBall((Entity*)p, &c, 0);
      PlaySound(SE_HELLBAT_EX);
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        p->mode[2] = 20;
      } else {
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[0]);
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      xs[0] = p->leftWallX + PIXEL(112);
      xs[1] = p->leftWallX + PIXEL(176);
      xs[2] = p->leftWallX + PIXEL(240);
      p->pos.x = xs[p->work[2] % 3];
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2] = 7;
      break;
    }
    case 20: {
      p->flags |= DISPLAY;
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 22: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 1));
      Hitbox_SetDefs(&p->body, &sHellbatHitboxDefs[0]);
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y + PIXEL(32);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        p->pos.x = UNK_COORD(p)->x + (p->work[2] >> 2) * PIXEL(1);
      } else {
        p->pos.x = UNK_COORD(p)->x - (p->work[2] >> 2) * PIXEL(1);
      }
      if ((p->work[2] >= 30) || (++p->work[2] >= 30)) {
        p->flags &= ~DISPLAY;
        p->work[2] = 8;
        p->mode[2]++;
      }
      break;
    }
    case 24: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 25: {
      SET_SPRITE_YFLIP(p->spr, FALSE);
      p->flags &= ~Y_FLIP;
      p->mode[1] = 5, p->mode[2] = 5, p->mode[3] = 0;
      break;
    }
  }
#else
  INCFUNC("asm/func/Hellbat_LaserCreeper.inc");
#endif
}

static bool32 nop_0804c9ec(Hellbat* p) { return TRUE; }

// 弱点の攻撃でひるんで床へ落ち, 属性の演出が消えたら姿を消す (Hellbat_Teleport)
static void Hellbat_Damage(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      PlaySound(SE_HELLBAT_STUN);
      if (p->flags & Y_FLIP) {
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        p->pos.y += PIXEL(57);
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + VELOCITY(p)->y)) {
        VELOCITY(p)->y = 0;
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(2);
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 5, p->mode[2] = 0;
  }
}

static bool32 nop_0804caa0(Hellbat* p) { return TRUE; }

// リコイルロッドで叩かれてゼロと反対側へ吹き飛び, 40 フレームたったら姿を消す
static void Hellbat_KnockBackDamage(Hellbat* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_HELLBAT_STUN);
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 11));
      if (pZero2->pos.x > p->pos.x) {
        VELOCITY(p)->x = -PIXEL(2);
        SET_FACING_2(p, TRUE);
      } else {
        VELOCITY(p)->x = PIXEL(2);
        SET_FACING_2(p, FALSE);
      }
      p->flags |= DISPLAY;
      if (p->flags & Y_FLIP) {
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        p->pos.y += PIXEL(57);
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
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(24), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      if (VELOCITY(p)->x < 0) {
        n = Collision_PushOutRight(p->pos.x - PIXEL(24), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 弱点の氷属性の攻撃を受けたら声を上げる, 属性の演出は残さない
static bool32 Hellbat_ApplyElementHit(Hellbat* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(17, (HitboxEntity*)p, &sHellbatElementCoord);
    if (p->elfx != NULL) {
      p->elfx = NULL;
      if ((p->body).hitElement == ELEMENT_ICE) {
        PlaySound(SE_HELLBAT_STUN);
      } else {
        p->elfx = NULL;
      }
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, リコイルロッドで叩かれたらノックバックさせる
static void Hellbat_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    Hellbat* p = (Hellbat*)body->owner;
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
    Hellbat* p = (Hellbat*)body->owner;
    if (p->mode[1] != 11) {
      p->mode[1] = 11, p->mode[2] = 0;
    }
  }
}

u16 Hellbat_NextMode(Hellbat* _, u32 a, bool32 rankAS) {
  s32 i;
  if (rankAS == 1) {
    for (i = 0; i < (s32)ARRAY_COUNT(sHellbatAttackModes); i++) {
      if (sHellbatAttackModes[i] == a) {
        return sHellbatAttackModes[(i + 1) % 6];
      }
    }
  } else {
    for (i = 0; i < (s32)ARRAY_COUNT(sHellbatAttackModes) - 1; i++) {
      if (sHellbatAttackModes[i] == a) {
        return sHellbatAttackModes[(i + 1) % 5];
      }
    }
  }
}

// プレイヤーとヘルバットが 80px 以上離れているなら TRUE を返す
bool32 Hellbat_IsFarAway(Hellbat* p) {
  s32 zx = pZero2->pos.x;
  s32 hellbat_x = p->pos.x;
  if ((zx - hellbat_x) > 0) {
    if ((zx - hellbat_x) < PIXEL(80)) {
      return FALSE;
    }
    return TRUE;
  } else {
    if ((hellbat_x - zx) >= PIXEL(80)) {
      return TRUE;
    }
    return FALSE;
  }
}

void Hellbat_FaceZero(Hellbat* p) {
  // const MotionID m = (p->spriteID << 8) | p->motion.id;
  if (((p->spriteID << 8) | p->motion.id) == MOTION(CM168_HELLBAT, 14)) {
    if (IsSpriteAnimEnd(p)) {
      if ((p->flags & X_FLIP) == 0) {
        SET_FACING_2(p, TRUE);
      } else {
        SET_FACING_2(p, FALSE);
      }
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 0));
    }
  } else if (pZero2->pos.x > p->pos.x) {
    if (!(p->flags & X_FLIP)) {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 14));
    }
  } else if (p->flags & X_FLIP) {
    SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 14));
  }
}

static const HitboxDef sHellbatHitboxDefs[29] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), -PIXEL(18), PIXEL(36), PIXEL(38)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(31), PIXEL(39)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(54), PIXEL(13), PIXEL(25)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 2,
           range : {PIXEL(0), -PIXEL(22), PIXEL(31), PIXEL(39)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 1,
           range : {PIXEL(0), -PIXEL(54), PIXEL(13), PIXEL(25)},
           },
    [5] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(20), -PIXEL(21), PIXEL(11), PIXEL(42)},
           },

    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 6,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(28), -PIXEL(33), PIXEL(27), PIXEL(18)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 5,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(28), -PIXEL(33), PIXEL(27), PIXEL(18)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(31), PIXEL(39)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(54), PIXEL(13), PIXEL(25)},
           },
    [10] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 2,
           range : {PIXEL(0), -PIXEL(22), PIXEL(31), PIXEL(39)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 1,
           range : {PIXEL(0), -PIXEL(54), PIXEL(13), PIXEL(25)},
           },
    [12] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(20), -PIXEL(21), PIXEL(11), PIXEL(42)},
           },

    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 7,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(28), -PIXEL(46), PIXEL(23), PIXEL(42)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 6,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(28), -PIXEL(46), PIXEL(23), PIXEL(42)},
           },
    [15] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 5,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(20), -PIXEL(46), PIXEL(18), PIXEL(42)},
           },
    [16] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(20), -PIXEL(46), PIXEL(18), PIXEL(42)},
           },
    [17] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), PIXEL(-61), PIXEL(27), PIXEL(38)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), PIXEL(-61), PIXEL(27), PIXEL(38)},
           },
    [19] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 1,
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [20] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-54), PIXEL(13), PIXEL(25)},
           },
    [21] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [22] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [23] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           hardness : METAL,
           remaining : 1,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [24] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [25] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [26] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-54), PIXEL(13), PIXEL(25)},
           },
    [27] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 1,
           range : {PIXEL(0), PIXEL(-22), PIXEL(31), PIXEL(39)},
           },
    [28] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 6,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-54), PIXEL(13), PIXEL(25)},
           },
};  // 0x08362F50

static const Coords32 sHellbatElementCoord = {PIXEL(0), -PIXEL(32)};  // 0x08363208

static const Coords32 sHellbatExplosionCoords[2] = {
    {PIXEL(0), -PIXEL(32)},
    {PIXEL(0), -PIXEL(32)},
};  // 0x08363210
