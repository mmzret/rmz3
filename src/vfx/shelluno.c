#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// Shelluno 撃破時の残骸 (跳ねて落ちたあと崩れる本体と, 飛び散る破片)

// Entity.work[1]
enum {
  DEBRIS_BODY = 0,  // 跳ねて落ちたあと崩れて DEBRIS_PART をばらまく本体 (Shelluno_Die)
  DEBRIS_PART,      // 飛び散る破片, モーションは呼び出し側が渡す (Shelluno_Die, DEBRIS_BODY)
};

static void ShellunoDebris_Init(EnemyDebris*);
static void ShellunoDebris_Update(EnemyDebris*);
static void ShellunoDebris_Die(EnemyDebris*);

const VFXRoutine gShellunoDebrisRoutine = {
    [ENTITY_INIT] = (void*)ShellunoDebris_Init,
    [ENTITY_UPDATE] = (void*)ShellunoDebris_Update,
    [ENTITY_DIE] = (void*)ShellunoDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* CreateShellunoDebrisBody(Coords32* c, u8 kind) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHELLUNO_DEBRIS);
    p->work[0] = kind, p->work[1] = DEBRIS_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateShellunoDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHELLUNO_DEBRIS);
    p->work[0] = kind, p->work[1] = DEBRIS_PART;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m, p->speedIdx = val;
  }
  return (void*)p;
}

static void ShellunoDebris_Init(EnemyDebris* p) {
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
    p->work[2] = 127 + (RANDOM(gRng) & 7);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  ShellunoDebris_Update(p);
}

static void ShellunoDebris_Mode0(EnemyDebris*);
void ShellunoDebris_Mode1(EnemyDebris*);
void ShellunoDebris_Mode2(EnemyDebris*);

static void ShellunoDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sShellunoDebrisModes[3] = {
      ShellunoDebris_Mode0,
      ShellunoDebris_Mode1,
      ShellunoDebris_Mode2,
  };  // 0x0836EE24

  if (IS_METTAUR) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    ShellunoDebris_Die(p);
    return;
  }
  (sShellunoDebrisModes[(p->mode)[1]])(p);
}

static void ShellunoDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void ShellunoDebris_Mode0(EnemyDebris* _) {}

// 跳ねて落ちる殻, 時間が来たら煙を出して破片に崩れる
void ShellunoDebris_Mode1(EnemyDebris* p) {
  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateShellunoDebrisParts(&c, p->work[0], MOTION(OM053_SHELLUNO, 6), n);
      CreateShellunoDebrisParts(&c, p->work[0], MOTION(OM053_SHELLUNO, 8), n);
    }
    PlaySound(SE_UNK_31);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 40;
      VELOCITY(p)->y = (RANDOM(gRng) & 0x1F) - PIXEL(1.5);
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const Coords32* const sShellunoDebrisSpeeds[3];

// モーションと val で決まる向きへ点滅しながら飛び, 床に落ちるか時間が来たら煙になって消える破片
void ShellunoDebris_Mode2(EnemyDebris* p) {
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
      const Coords32* speeds = sShellunoDebrisSpeeds[p->partMotion % 3];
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
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 破片の初速, モーション (MOTION(OM053_SHELLUNO, 6..8)) ごとに 4 通りあり, CreateShellunoDebrisParts の val で選ぶ
static const Coords32 sShellunoDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2)},       {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},   {PIXEL(1.125), -PIXEL(1.375)}  },
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}      },
    {{-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)},   {PIXEL(1.125), -PIXEL(2)},     {-PIXEL(0.6875), -PIXEL(1.375)}},
};

static const Coords32* const sShellunoDebrisSpeeds[3] = {
    sShellunoDebrisSpeedRows[0],
    sShellunoDebrisSpeedRows[1],
    sShellunoDebrisSpeedRows[2],
};  // 0x0836EE90
