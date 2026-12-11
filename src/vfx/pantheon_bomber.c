#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// パンテオンボマー撃破時の残骸 (崩れる胴体と, 飛び散る破片)

// Entity.work[1]
enum {
  DEBRIS_BODY = 0,  // 崩れて DEBRIS_PART をばらまく胴体 (PantheonBomber_Die)
  DEBRIS_PART,      // 飛び散る破片, モーションは呼び出し側が渡す (PantheonBomber_Die, DEBRIS_BODY)
};

static const Coords32* const sPBomberDebrisSpeeds[3];

static void PBomberDebris_Init(EnemyDebris*);
static void PBomberDebris_Update(EnemyDebris*);
static void PBomberDebris_Die(EnemyDebris*);

const VFXRoutine gPBomberDebrisRoutine = {
    [ENTITY_INIT] = (void*)PBomberDebris_Init,
    [ENTITY_UPDATE] = (void*)PBomberDebris_Update,
    [ENTITY_DIE] = (void*)PBomberDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* CreatePBomberDebrisBody(Coords32* c, u8 kind) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PBOMBER_DEBRIS);
    p->work[0] = kind, p->work[1] = DEBRIS_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreatePBomberDebrisParts(Coords32* c, u8 kind, MotionID m, u32 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PBOMBER_DEBRIS);
    p->work[0] = kind, p->work[1] = DEBRIS_PART;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = n;
  }
  return (void*)p;
}

static void PBomberDebris_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  if (p->work[0] == 0) {
    VELOCITY(p)->x = -PIXEL(3) / 4;
  } else {
    VELOCITY(p)->x = PIXEL(3) / 4;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == DEBRIS_BODY) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    p->work[2] = 127 + (RANDOM(gRng) & 7);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  PBomberDebris_Update(p);
}

static void PBomberDebris_Mode0(EnemyDebris*);
static void PBomberDebris_UpdateBody(EnemyDebris*);
static void PBomberDebris_UpdatePart(EnemyDebris*);

static void PBomberDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sPBomberDebrisModes[3] = {
      PBomberDebris_Mode0,
      PBomberDebris_UpdateBody,
      PBomberDebris_UpdatePart,
  };

  if (IS_METTAUR) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    PBomberDebris_Die(p);
    return;
  }
  (sPBomberDebrisModes[(p->mode)[1]])(p);
}

static void PBomberDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void PBomberDebris_Mode0(EnemyDebris* _) {}

// 跳ね上がって落ち, 時間切れか地形に当たると煙を出して破片を 3 つばらまいて消える
static void PBomberDebris_UpdateBody(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreatePBomberDebrisParts(&c, p->work[0], MOTION(OM105_PANTHEON_BOMBER, 8), n);
      CreatePBomberDebrisParts(&c, p->work[0], MOTION(OM105_PANTHEON_BOMBER, 9), n);
      CreatePBomberDebrisParts(&c, p->work[0], MOTION(OM105_PANTHEON_BOMBER, 10), n);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreatePBomberDebrisParts(&c, p->work[0], MOTION(OM105_PANTHEON_BOMBER, 8), n);
      CreatePBomberDebrisParts(&c, p->work[0], MOTION(OM105_PANTHEON_BOMBER, 9), n);
      CreatePBomberDebrisParts(&c, p->work[0], MOTION(OM105_PANTHEON_BOMBER, 10), n);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->y = -PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 跳ね上がって点滅しながら落ち, 時間切れか地形に当たると煙を出して消える
static void PBomberDebris_UpdatePart(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0 || ((attr = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sPBomberDebrisSpeeds[p->partMotion % 3];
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

// 破片の初速, モーションごとに 4 通りあり, Create 側の n で選ぶ
// clang-format off
static const Coords32 sPBomberDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2.375)}, {-PIXEL(0.6875), -PIXEL(1.625)}, {-PIXEL(0.6875), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(1.625)}},
    {{-PIXEL(0.6875), -PIXEL(1.625)}, {-PIXEL(0.6875), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(1.625)}, {PIXEL(1.125), -PIXEL(2.375)}},
    {{-PIXEL(0.6875), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(1.625)}, {PIXEL(1.125), -PIXEL(2.375)}, {-PIXEL(0.6875), -PIXEL(1.625)}},
};
// clang-format on

static const Coords32* const sPBomberDebrisSpeeds[3] = {
    sPBomberDebrisSpeedRows[0],
    sPBomberDebrisSpeedRows[1],
    sPBomberDebrisSpeedRows[2],
};
