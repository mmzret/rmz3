#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// バットリング撃破時の残骸 (歩いたあと崩れる体と, 飛び散る破片)

static const Coords32* const sBatringDebrisSpeeds[3];

static void BatringDebris_Init(EnemyDebris*);
static void BatringDebris_Update(EnemyDebris*);
static void BatringDebris_Die(EnemyDebris*);

const VFXRoutine gBatringDebrisRoutine = {
    [ENTITY_INIT] = (void*)BatringDebris_Init,
    [ENTITY_UPDATE] = (void*)BatringDebris_Update,
    [ENTITY_DIE] = (void*)BatringDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* CreateBatringDebrisBody(Coords32* c, u8 xflip) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BATRING_DEBRIS);
    p->work[0] = xflip, p->work[1] = 0;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateBatringDebrisParts(Coords32* c, u8 xflip, MotionID m, s32 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BATRING_DEBRIS);
    p->work[0] = xflip, p->work[1] = 1;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = n;
  }
  return (Entity*)p;
}

static void BatringDebris_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->work[2] = 0xFF;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = PIXEL(3) / 8;
  } else {
    SET_FACING(p, TRUE);
    VELOCITY(p)->x = -PIXEL(3) / 8;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == 0) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    p->work[2] = 127 + (RANDOM(gRng) & 7);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  BatringDebris_Update(p);
}

static void BatringDebris_Mode0(EnemyDebris*);
static void BatringDebris_Body(EnemyDebris*);
static void BatringDebris_Part(EnemyDebris*);

static void BatringDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sBatringDebrisModes[3] = {
      BatringDebris_Mode0,
      BatringDebris_Body,
      BatringDebris_Part,
  };
  if (IS_METTAUR) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    BatringDebris_Die(p);
    return;
  }
  (sBatringDebrisModes[p->mode[1]])(p);
}

static void BatringDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void BatringDebris_Mode0(EnemyDebris* _) {}

// 崩れる体, 歩くように進みながら落ち, 床に着くか時間が来ると煙を出して破片をばらまき消える
static void BatringDebris_Body(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    u32 n;
    Coords32 c;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateBatringDebrisParts(&c, p->work[0], MOTION(OM006_BATRING, 8), n);
    CreateBatringDebrisParts(&c, p->work[0], MOTION(OM006_BATRING, 9), n);
    CreateBatringDebrisParts(&c, p->work[0], MOTION(OM006_BATRING, 10), n);
    PlaySound(SE_ENEMY_EXPLODE);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
    u32 n;
    Coords32 c;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateBatringDebrisParts(&c, p->work[0], MOTION(OM006_BATRING, 8), n);
    CreateBatringDebrisParts(&c, p->work[0], MOTION(OM006_BATRING, 9), n);
    CreateBatringDebrisParts(&c, p->work[0], MOTION(OM006_BATRING, 10), n);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->y = 0;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 7));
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

// モーションと n で決まる向きへ点滅しながら飛ぶ破片, 床に落ちるか時間が来たら煙になって消える
static void BatringDebris_Part(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sBatringDebrisSpeeds[p->partMotion % 3];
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

// 破片の初速, モーション (MOTION(OM006_BATRING, 8..10)) ごとに 4 通りあり, CreateBatringDebrisParts の n で選ぶ
static const Coords32 sBatringDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2)},       {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},   {PIXEL(1.125), -PIXEL(1.375)}  },
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}      },
    {{-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)},   {PIXEL(1.125), -PIXEL(2)},     {-PIXEL(0.6875), -PIXEL(1.375)}},
};

static const Coords32* const sBatringDebrisSpeeds[3] = {
    sBatringDebrisSpeedRows[0],
    sBatringDebrisSpeedRows[1],
    sBatringDebrisSpeedRows[2],
};  // 0x0836E9C4
