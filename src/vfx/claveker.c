#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// クラベッガー撃破時の残骸 (崩れる本体と, 飛び散る破片)
// 天井に張り付いている敵なので, 破片の初速表 (sClavekerDebrisSpeedRows) は縦の初速が下向き

// Entity.work[1]
enum {
  DEBRIS_BODY = 0,  // 崩れて DEBRIS_PART をばらまく本体 (Claveker_Die)
  DEBRIS_PART,      // 飛び散る破片, モーションは呼び出し側が渡す (Claveker_Die, DEBRIS_BODY)
};

static void ClavekerDebris_Init(EnemyDebris*);
static void ClavekerDebris_Update(EnemyDebris*);
static void ClavekerDebris_Die(EnemyDebris*);

const VFXRoutine gClavekerDebrisRoutine = {
    [ENTITY_INIT] = (void*)ClavekerDebris_Init,
    [ENTITY_UPDATE] = (void*)ClavekerDebris_Update,
    [ENTITY_DIE] = (void*)ClavekerDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyDebris* CreateClavekerDebrisBody(Coords32* c, u8 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CLAVEKER_DEBRIS);
    p->work[0] = n, p->work[1] = DEBRIS_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateClavekerDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CLAVEKER_DEBRIS);
    p->work[0] = kind, p->work[1] = DEBRIS_PART;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = val;
  }
  return (void*)p;
}

static void ClavekerDebris_Init(EnemyDebris* p) {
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
  ClavekerDebris_Update(p);
}

static void ClavekerDebris_Mode0(EnemyDebris*);
static void ClavekerDebris_Body(EnemyDebris*);
static void ClavekerDebris_Part(EnemyDebris*);

static void ClavekerDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sClavekerDebrisModes[3] = {
      ClavekerDebris_Mode0,
      ClavekerDebris_Body,
      ClavekerDebris_Part,
  };  // 0x0836F5C0
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    ClavekerDebris_Die(p);
    return;
  }
  (sClavekerDebrisModes[p->mode[1]])(p);
}

static void ClavekerDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void ClavekerDebris_Mode0(EnemyDebris* _) {}

static const Coords32* const sClavekerDebrisSpeeds[3];

// 崩れる本体, 落ちていき, 床に着くか時間が来ると煙を出して破片をばらまき消える
static void ClavekerDebris_Body(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    u32 n;
    Coords32 c;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateClavekerDebrisParts(&c, p->work[0], MOTION(OM117_CLAVEKER, 7), n);
    CreateClavekerDebrisParts(&c, p->work[0], MOTION(OM117_CLAVEKER, 8), n);
    CreateClavekerDebrisParts(&c, p->work[0], MOTION(OM117_CLAVEKER, 9), n);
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
    CreateClavekerDebrisParts(&c, p->work[0], MOTION(OM117_CLAVEKER, 7), n);
    CreateClavekerDebrisParts(&c, p->work[0], MOTION(OM117_CLAVEKER, 8), n);
    CreateClavekerDebrisParts(&c, p->work[0], MOTION(OM117_CLAVEKER, 9), n);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 6));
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

// モーションと val で決まる向きへ点滅しながら飛ぶ破片, 床に落ちるか時間が来たら煙になって消える
static void ClavekerDebris_Part(EnemyDebris* p) {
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
      const Coords32* speeds = sClavekerDebrisSpeeds[p->partMotion % 3];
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

// 破片の初速, モーション (MOTION(OM117_CLAVEKER, 7..9)) ごとに 4 通りあり, CreateClavekerDebrisParts の val で選ぶ
static const Coords32 sClavekerDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), PIXEL(2.375)},   {-PIXEL(0.6875), PIXEL(1.625)}, {-PIXEL(0.6875), PIXEL(2.375)}, {PIXEL(1.125), PIXEL(1.625)}  },
    {{-PIXEL(0.6875), PIXEL(1.625)}, {-PIXEL(0.6875), PIXEL(2.375)}, {PIXEL(1.125), PIXEL(1.625)},   {PIXEL(1.125), PIXEL(2.375)}  },
    {{-PIXEL(0.6875), PIXEL(2.375)}, {PIXEL(1.125), PIXEL(1.625)},   {PIXEL(1.125), PIXEL(2.375)},   {-PIXEL(0.6875), PIXEL(1.625)}},
};

static const Coords32* const sClavekerDebrisSpeeds[3] = {
    sClavekerDebrisSpeedRows[0],
    sClavekerDebrisSpeedRows[1],
    sClavekerDebrisSpeedRows[2],
};  // 0x0836F62C
