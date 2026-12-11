#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"
#include "vm.h"
#include "world_collision.h"

// ヘルバット・シルトの VFX (コウモリ弾の破片, 電撃, エコーウェーブの輪など)

// Entity.work[1]
enum {
  HELLBAT_BODY = 0,       // 未使用, 本体の一部の絵 (CM168_HELLBAT anim 13)
  HELLBAT_BAT_DEBRIS,     // コウモリ弾の破片, モーションは呼び出し側が渡す (HellbatProj_BatMode1)
  HELLBAT_ELECTRIC_BEAM,  // 電撃の柱 (Hellbat_LaserCreeper, HellbatProj_CreeperBallMode1)
  HELLBAT_ECHO_RING,      // エコーウェーブの輪, work[0] が 0..3 なら縦, 4..5 なら横 (HellbatProj_EchoWaveMode1)
};

static const Coords32* const sHellbatDebrisSpeeds[3];
static const MotionID sHellbatEchoRingMotionsV[3];
static const MotionID sHellbatEchoRingMotionsH[3];

static void HellbatVFX_Init(EnemyDebris*);
static void HellbatVFX_Update(EnemyDebris*);
static void HellbatVFX_Die(EnemyDebris*);

const VFXRoutine gHellbatVFXRoutine = {
    [ENTITY_INIT] = (void*)HellbatVFX_Init,
    [ENTITY_UPDATE] = (void*)HellbatVFX_Update,
    [ENTITY_DIE] = (void*)HellbatVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* Unused_CreateHellbatBody(Entity* e, Coords32* c, u8 kind) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_HELLBAT);
    p->work[0] = kind, p->work[1] = HELLBAT_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return p;
}

Entity* CreateHellbatBatDebris(Coords32* c, u8 kind, MotionID m, u32 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_HELLBAT);
    p->work[0] = kind, p->work[1] = HELLBAT_BAT_DEBRIS;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = n;
  }
  return (void*)p;
}

Entity* CreateHellbatElectricBeam(Entity* e, Coords32* c, u8 kind, u8 onFloor) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_HELLBAT);
    p->work[0] = kind;
    p->unk_7c = onFloor;
    p->work[1] = HELLBAT_ELECTRIC_BEAM;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return (void*)p;
}

Entity* CreateHellbatEchoRing(Entity* e, Coords32* c, u8 kind, bool8 xflip) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_HELLBAT);
    p->work[0] = kind;
    p->unk_7c = xflip;
    p->work[1] = HELLBAT_ECHO_RING;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return (void*)p;
}

static void HellbatVFX_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = PIXEL(1) / 2;
  } else {
    SET_FACING(p, TRUE);
    VELOCITY(p)->x = -PIXEL(1) / 2;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == HELLBAT_BODY) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == HELLBAT_BAT_DEBRIS) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == HELLBAT_ELECTRIC_BEAM) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == HELLBAT_ECHO_RING) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  HellbatVFX_Update(p);
}

static void HellbatVFX_UpdateBatDebris(EnemyDebris*);
static void HellbatVFX_UpdateBody(EnemyDebris*);
static void HellbatVFX_UpdateElectricBeam(EnemyDebris*);
static void HellbatVFX_UpdateEchoRing(EnemyDebris*);

static void HellbatVFX_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sHellbatVFXModes[4] = {
      HellbatVFX_UpdateBatDebris,
      HellbatVFX_UpdateBody,
      HellbatVFX_UpdateElectricBeam,
      HellbatVFX_UpdateEchoRing,
  };  // 0x0836EEF8
  (sHellbatVFXModes[(p->mode)[1]])(p);
}

static void HellbatVFX_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 跳ね上がって点滅しながら落ち, 時間切れか地形に当たると煙を出して消える
static void HellbatVFX_UpdateBatDebris(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0 || ((attr = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sHellbatDebrisSpeeds[p->partMotion % 3];
      VELOCITY(p)->y = speeds[p->speedIdx].y + (RANDOM(gRng) & 0x1F);
      VELOCITY(p)->x = speeds[p->speedIdx].x - (RANDOM(gRng) & 0x3F);
      SetSpriteAnimation(p, p->partMotion);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ヘルバットの横 12 ピクセルへ寄っていき, 表示をヘルバットに合わせる
static void HellbatVFX_UpdateBody(EnemyDebris* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM168_HELLBAT, 13));
      p->work[2] = 30;
      if (VELOCITY(p)->x > 0) {
        UNK_COORD(p)->x = ((p->owner)->pos).x + PIXEL(12);
      } else {
        UNK_COORD(p)->x = ((p->owner)->pos).x - PIXEL(12);
      }
      VELOCITY(p)->y = 0x80;
      UNK_COORD(p)->y = ((p->owner)->pos).y + PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += ((UNK_COORD(p)->x - p->pos.x) << 4) >> 8;
      p->pos.y += ((UNK_COORD(p)->y - p->pos.y) << 4) >> 8;
      UpdateSpriteAnimation(p);
      if ((p->owner)->flags & DISPLAY) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      break;
    }
    case 2: {
      if (((p->owner)->actor)->signals & (1 << 7)) {
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// unk_7c が 0 ならヘルバットの下に付いて動き, ヘルバットが別の行動に移ると消える, 1 なら床に置いてすぐ消す
static void HellbatVFX_UpdateElectricBeam(EnemyDebris* p) {
  if (p->unk_7c == 0) {
    Entity* e = p->owner;
    if (e->mode[0] >= 2 || (e->mode[1] == 10 || e->mode[1] == 11)) {
      SET_VFX_ROUTINE(p, ENTITY_DIE);
      return;
    }
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 1));
        SET_YFLIP(p, TRUE);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        p->pos.x = ((p->owner)->pos).x - PIXEL(1);
        p->pos.y = ((p->owner)->pos).y + PIXEL(46);
        UpdateSpriteAnimation(p);
        if ((p->owner)->mode[2] >= 10) {
          SET_VFX_ROUTINE(p, ENTITY_DIE);
        }
        break;
      }
    }
  }
  if (p->unk_7c == 1) {
    switch (p->mode[2]) {
      case 0: {
        p->work[2] = 1;
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 4));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        UpdateSpriteAnimation(p);
        p->work[2]--;
        if (p->work[2] == 0) {
          SET_VFX_ROUTINE(p, ENTITY_DIE);
        }
        break;
      }
    }
  }
}

// 10 フレームごとにモーションを進めて 3 段階で消える
static void HellbatVFX_UpdateEchoRing(EnemyDebris* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 7));
      } else if (p->work[0] == 1) {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 7));
      } else if (p->work[0] == 2) {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 7));
      } else if (p->work[0] == 3) {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 7));
      } else if (p->work[0] == 4) {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 11));
      } else if (p->work[0] == 5) {
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 11));
      }
      SET_FACING(p, p->unk_7c & 1);
      p->work[3] = 3;
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 10;
        if ((p->work[3] == 0) || (--p->work[3] == 0)) {
          SET_VFX_ROUTINE(p, ENTITY_DIE);
        } else if (p->work[0] <= 3) {
          SetSpriteAnimation(p, sHellbatEchoRingMotionsV[p->work[3] - 1]);
        } else {
          SetSpriteAnimation(p, sHellbatEchoRingMotionsH[p->work[3] - 1]);
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 破片の初速, モーションごとに 4 通りあり, Create 側の n で選ぶ
// clang-format off
static const Coords32 sHellbatDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2)}, {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)}, {PIXEL(1.125), -PIXEL(1.375)}},
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)}, {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}},
    {{-PIXEL(0.6875), -PIXEL(2)}, {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}, {-PIXEL(0.6875), -PIXEL(1.375)}},
};
// clang-format on

static const Coords32* const sHellbatDebrisSpeeds[3] = {
    sHellbatDebrisSpeedRows[0],
    sHellbatDebrisSpeedRows[1],
    sHellbatDebrisSpeedRows[2],
};

// エコーウェーブの輪が消えていくモーション, 残り段数 - 1 で引く, V は縦向き, H は横向き
static const MotionID sHellbatEchoRingMotionsV[3] = {
    MOTION(CM169_HELLBAT_LASER, 9),
    MOTION(CM169_HELLBAT_LASER, 8),
    MOTION(CM169_HELLBAT_LASER, 7),
};

static const MotionID sHellbatEchoRingMotionsH[3] = {
    MOTION(CM169_HELLBAT_LASER, 13),
    MOTION(CM169_HELLBAT_LASER, 12),
    MOTION(CM169_HELLBAT_LASER, 11),
};
