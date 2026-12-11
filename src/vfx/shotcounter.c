#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// ショットカウンター撃破時の残骸 (動いたあと崩れる本体と, 飛び散る破片)

// Entity.work[1]
enum {
  DEBRIS_BODY = 0,  // 動いたあと崩れて DEBRIS_PART をばらまく本体 (Shotcounter_Die)
  DEBRIS_PART,      // 飛び散る破片, モーションは呼び出し側が渡す (Shotcounter_Die, DEBRIS_BODY)
};

static void ShotcounterDebris_Init(EnemyDebris*);
static void ShotcounterDebris_Update(EnemyDebris*);
static void ShotcounterDebris_Die(EnemyDebris*);

const VFXRoutine gShotcounterDebrisRoutine = {
    [ENTITY_INIT] = (void*)ShotcounterDebris_Init,
    [ENTITY_UPDATE] = (void*)ShotcounterDebris_Update,
    [ENTITY_DIE] = (void*)ShotcounterDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

EnemyDebris* CreateShotcounterDebrisBody(Coords32* c, u8 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHOTCOUNTER_DEBRIS);
    p->work[0] = n, p->work[1] = DEBRIS_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateShotcounterDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHOTCOUNTER_DEBRIS);
    p->work[0] = kind, p->work[1] = DEBRIS_PART;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = val;
  }
  return (void*)p;
}

static void ShotcounterDebris_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = -PIXEL(3) / 4;
  } else {
    SET_FACING(p, TRUE);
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
  ShotcounterDebris_Update(p);
}

static void ShotcounterDebris_Mode0(EnemyDebris*);
static void ShotcounterDebris_Body(EnemyDebris*);
static void ShotcounterDebris_Part(EnemyDebris*);

static void ShotcounterDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sShotcounterDebrisModes[3] = {
      ShotcounterDebris_Mode0,
      ShotcounterDebris_Body,
      ShotcounterDebris_Part,
  };  // 0x0836E8CC

  if (IS_METTAUR) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    ShotcounterDebris_Die(p);
    return;
  }
  (sShotcounterDebrisModes[(p->mode)[1]])(p);
}

static void ShotcounterDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void ShotcounterDebris_Mode0(EnemyDebris* _) {}

// 崩れる本体, 跳ね上がって落ち, 床に着くか時間が来ると煙を出して破片をばらまき消える
static void ShotcounterDebris_Body(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    u32 n;
    Coords32 c;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateShotcounterDebrisParts(&c, p->work[0], MOTION(OM004_SHOTCOUNTER, 9), n);
    CreateShotcounterDebrisParts(&c, p->work[0], MOTION(OM004_SHOTCOUNTER, 10), n);
    CreateShotcounterDebrisParts(&c, p->work[0], MOTION(OM004_SHOTCOUNTER, 11), n);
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
    CreateShotcounterDebrisParts(&c, p->work[0], MOTION(OM004_SHOTCOUNTER, 9), n);
    CreateShotcounterDebrisParts(&c, p->work[0], MOTION(OM004_SHOTCOUNTER, 10), n);
    CreateShotcounterDebrisParts(&c, p->work[0], MOTION(OM004_SHOTCOUNTER, 11), n);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->y = -PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 7));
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

static const Coords32* const sShotcounterDebrisSpeeds[3];

// モーションと val で決まる向きへ点滅しながら飛ぶ破片, 床に落ちるか時間が来たら煙になって消える
static void ShotcounterDebris_Part(EnemyDebris* p) {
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
      const Coords32* speeds = sShotcounterDebrisSpeeds[p->partMotion % 3];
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

// 破片の初速, モーション (MOTION(OM004_SHOTCOUNTER, 9..11)) ごとに 4 通りあり, CreateShotcounterDebrisParts の val で選ぶ
static const Coords32 sShotcounterDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2)},       {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},   {PIXEL(1.125), -PIXEL(1.375)}  },
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}      },
    {{-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)},   {PIXEL(1.125), -PIXEL(2)},     {-PIXEL(0.6875), -PIXEL(1.375)}},
};

static const Coords32* const sShotcounterDebrisSpeeds[3] = {
    sShotcounterDebrisSpeedRows[0],
    sShotcounterDebrisSpeedRows[1],
    sShotcounterDebrisSpeedRows[2],
};  // 0x0836E938
