#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// モスジーロ の VFX (撃破時の残骸と, 飛んでいる間に出す鱗粉)

// Entity.work[1]
enum {
  MOTHJIRO_DEBRIS_BODY = 0,  // 崩れて MOTHJIRO_DEBRIS_PART をばらまく本体 (Mothjiro_Die)
  MOTHJIRO_DEBRIS_PART,      // 飛び散る破片, モーションは呼び出し側が渡す (Mothjiro_Die, MOTHJIRO_DEBRIS_BODY)
  MOTHJIRO_SCALE_DUST,       // 鱗粉 (Mothjiro_Mode0..3)
};

static const EnemyDebrisFunc sMothjiroVFXModes[3];
static const Coords32* const sMothjiroDebrisSpeeds[3];

static void MothjiroVFX_Init(EnemyDebris*);
static void MothjiroVFX_Update(EnemyDebris*);
static void MothjiroVFX_Die(EnemyDebris*);

const VFXRoutine gMothjiroVFXRoutine = {
    [ENTITY_INIT] = (void*)MothjiroVFX_Init,
    [ENTITY_UPDATE] = (void*)MothjiroVFX_Update,
    [ENTITY_DIE] = (void*)MothjiroVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* CreateMothjiroDebrisBody(Coords32* c, u8 kind) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MOTHJIRO);
    p->work[0] = kind, p->work[1] = MOTHJIRO_DEBRIS_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateMothjiroDebrisParts(Coords32* c, u8 kind, MotionID m, u32 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MOTHJIRO);
    p->work[0] = kind, p->work[1] = MOTHJIRO_DEBRIS_PART;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = n;
  }
  return (void*)p;
}

EnemyDebris* CreateMothjiroScaleDust(Coords32* c, u8 kind) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MOTHJIRO);
    p->work[0] = kind, p->work[1] = MOTHJIRO_SCALE_DUST;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

static void MothjiroVFX_Init(EnemyDebris* p) {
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

  if (p->work[1] == MOTHJIRO_DEBRIS_BODY) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == MOTHJIRO_DEBRIS_PART) {
    p->work[2] = 127 + (RANDOM(gRng) & 7);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }
  MothjiroVFX_Update(p);
}

static void MothjiroVFX_Update(EnemyDebris* p) {
  if (IS_METTAUR) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    MothjiroVFX_Die(p);
    return;
  }
  (sMothjiroVFXModes[(p->mode)[1]])(p);
}

static void MothjiroVFX_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 左右のどちらかへ流されながら舞い落ち, 消える前は点滅を間引く
static void MothjiroVFX_UpdateScaleDust(EnemyDebris* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 23;
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 3));
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      // IDIOM(plus-minus-n)
      UNK_COORD(p)->x = (RANDOM(gRng) & 0x7F) - 0x40;
      p->work[2] = 50;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[2] > 20) {
        if (p->work[3] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else {
        if (p->work[3] % 3 == 0) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (UNK_COORD(p)->x > 0) {
        VELOCITY(p)->x += 8;
        if (VELOCITY(p)->x > UNK_COORD(p)->x) VELOCITY(p)->x = UNK_COORD(p)->x;
      } else {
        VELOCITY(p)->x += UNK_COORD(p)->x - 8;  // 正の側と違い目標の速度ごと足している (原典どおり)
        if (VELOCITY(p)->x < UNK_COORD(p)->x) VELOCITY(p)->x = UNK_COORD(p)->x;
      }
      VELOCITY(p)->y += 8;
      if (VELOCITY(p)->y > PIXEL(1)) VELOCITY(p)->y = PIXEL(1);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 跳ね上がって落ち, 時間切れか地形に当たると煙を出して破片を 3 つばらまいて消える
static void MothjiroVFX_UpdateBody(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateMothjiroDebrisParts(&c, p->work[0], MOTION(OM107_MOTHJIRO, 4), n);
      CreateMothjiroDebrisParts(&c, p->work[0], MOTION(OM107_MOTHJIRO, 5), n);
      CreateMothjiroDebrisParts(&c, p->work[0], MOTION(OM107_MOTHJIRO, 6), n);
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
      CreateMothjiroDebrisParts(&c, p->work[0], MOTION(OM107_MOTHJIRO, 4), n);
      CreateMothjiroDebrisParts(&c, p->work[0], MOTION(OM107_MOTHJIRO, 5), n);
      CreateMothjiroDebrisParts(&c, p->work[0], MOTION(OM107_MOTHJIRO, 6), n);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->y = -PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 2));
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
static void MothjiroVFX_UpdatePart(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0 || ((attr = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sMothjiroDebrisSpeeds[p->partMotion % 3];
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

static const EnemyDebrisFunc sMothjiroVFXModes[3] = {
    MothjiroVFX_UpdateScaleDust,
    MothjiroVFX_UpdateBody,
    MothjiroVFX_UpdatePart,
};

// 破片の初速, モーションごとに 4 通りあり, Create 側の n で選ぶ
// clang-format off
static const Coords32 sMothjiroDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2.375)}, {-PIXEL(0.6875), -PIXEL(1.625)}, {-PIXEL(0.6875), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(1.625)}},
    {{-PIXEL(0.6875), -PIXEL(1.625)}, {-PIXEL(0.6875), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(1.625)}, {PIXEL(1.125), -PIXEL(2.375)}},
    {{-PIXEL(0.6875), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(1.625)}, {PIXEL(1.125), -PIXEL(2.375)}, {-PIXEL(0.6875), -PIXEL(1.625)}},
};
// clang-format on

static const Coords32* const sMothjiroDebrisSpeeds[3] = {
    sMothjiroDebrisSpeedRows[0],
    sMothjiroDebrisSpeedRows[1],
    sMothjiroDebrisSpeedRows[2],
};
