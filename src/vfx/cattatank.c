#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "sound.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// キャタタンク撃破時の残骸 (崩れる本体と, 飛び散る破片)

// Entity.work[1]
enum {
  DEBRIS_BODY = 0,  // 崩れて DEBRIS_PART をばらまく本体 (Cattatank_Die)
  DEBRIS_PART,      // 飛び散る破片, モーションは呼び出し側が渡す (Cattatank_Die, DEBRIS_BODY)
};

static void CattatankDebris_Init(EnemyDebris*);
static void CattatankDebris_Update(EnemyDebris*);
static void CattatankDebris_Die(EnemyDebris*);

const VFXRoutine gCattatankDebrisRoutine = {
    [ENTITY_INIT] = (void*)CattatankDebris_Init,
    [ENTITY_UPDATE] = (void*)CattatankDebris_Update,
    [ENTITY_DIE] = (void*)CattatankDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* CreateCattatankDebrisBody(Coords32* c, u8 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CATTATANK_DEBRIS);
    p->work[0] = n, p->work[1] = DEBRIS_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateCattatankDebrisParts(Coords32* c, u8 n, MotionID m, u32 val) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CATTATANK_DEBRIS);
    p->work[0] = n, p->work[1] = DEBRIS_PART;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = val;
  }
  return (void*)p;
}

static void CattatankDebris_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }

  if (p->work[0] == 0) {
    VELOCITY(p)->x = -PIXEL(1) / 2;
  } else {
    VELOCITY(p)->x = PIXEL(1) / 2;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == DEBRIS_BODY) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    p->work[2] = 96 + (RANDOM(gRng) & 7);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  CattatankDebris_Update(p);
}

static void CattatankDebris_Mode0(EnemyDebris*);
static void CattatankDebris_Body(EnemyDebris*);
static void CattatankDebris_Part(EnemyDebris*);

static void CattatankDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sCattatankDebrisModes[3] = {
      CattatankDebris_Mode0,
      CattatankDebris_Body,
      CattatankDebris_Part,
  };
  (sCattatankDebrisModes[(p->mode)[1]])(p);
}

static void CattatankDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void CattatankDebris_Mode0(EnemyDebris* _) {}

// 崩れる本体, 跳ね上がって落ち, 時間が来ると煙を出して破片をばらまき消える
static void CattatankDebris_Body(EnemyDebris* p) {
  if (--p->work[2] == 0) {
    u32 n;
    Coords32 c;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateCattatankDebrisParts(&c, p->work[0], MOTION(OM213_CATTATANK, 14), n);
    CreateCattatankDebrisParts(&c, p->work[0], MOTION(OM213_CATTATANK, 13), n);
    CreateCattatankDebrisParts(&c, p->work[0], MOTION(OM213_CATTATANK, 14), n);
    PlaySound(SE_ENEMY_EXPLODE);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 30;
      VELOCITY(p)->y = -PIXEL(1.5);
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.0625);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const Coords32* const sCattatankDebrisSpeeds[3];

// モーションと val で決まる向きへ飛ぶ破片, 床に落ちるか時間が来たら, 画面の近くなら煙と爆発音を出して消える
static void CattatankDebris_Part(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    if (Camera_GetDistance(CAM, &p->pos) <= PIXEL(32)) {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
      PlaySound(SE_ENEMY_EXPLODE);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0) {
    if (Camera_GetDistance(CAM, &p->pos) <= PIXEL(32)) {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
      PlaySound(SE_ENEMY_EXPLODE);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sCattatankDebrisSpeeds[p->partMotion % 3];
      VELOCITY(p)->y = speeds[p->speedIdx].y + (RANDOM(gRng) & 0x1F);
      VELOCITY(p)->x = speeds[p->speedIdx].x - (RANDOM(gRng) & 0x3F);
      SetSpriteAnimation(p, p->partMotion);
      p->flags |= DISPLAY;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 破片の初速, モーション (MOTION(OM213_CATTATANK, 13..15)) ごとに 4 通りあり, CreateCattatankDebrisParts の val で選ぶ
static const Coords32 sCattatankDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2)},       {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},   {PIXEL(1.125), -PIXEL(1.375)}  },
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}      },
    {{-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)},   {PIXEL(1.125), -PIXEL(2)},     {-PIXEL(0.6875), -PIXEL(1.375)}},
};

static const Coords32* const sCattatankDebrisSpeeds[3] = {
    sCattatankDebrisSpeedRows[0],
    sCattatankDebrisSpeedRows[1],
    sCattatankDebrisSpeedRows[2],
};  // 0x0836F920
