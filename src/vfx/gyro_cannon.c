#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/broken_part.h"

// ジャイロキャノン撃破時に残る本体

// Entity.work[0]
enum {
  DEBRIS_BODY = 0,        // 砲身が付いたままの本体 (GyroCannon_Death2)
  DEBRIS_BODY_NO_BARREL,  // 砲身が取れて赤い断面が見える本体 (GyroCannon_Death1)
};

static void GyroCannonDebris_Init(VFX*);
static void GyroCannonDebris_Update(VFX*);
static void GyroCannonDebris_Die(VFX*);

extern const BrokenPartDef gGyroCannonBrokenParts[4];

const VFXRoutine gGyroCannonDebrisRoutine = {
    [ENTITY_INIT] = (void*)GyroCannonDebris_Init,
    [ENTITY_UPDATE] = (void*)GyroCannonDebris_Update,
    [ENTITY_DIE] = (void*)GyroCannonDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateGyroCannonDebris(Coords32* c, bool8 xflip, u8 kind) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_GYRO_CANNON_DEBRIS);
    p->pos = *c;
    SET_FACING(p, xflip);
    p->work[0] = kind;
  }
}

static void GyroCannonDebris_InitWithBarrel(VFX*);
static void GyroCannonDebris_InitNoBarrel(VFX*);

static void GyroCannonDebris_Init(VFX* p) {
  static const VFXFunc sGyroCannonDebrisInits[] = {
      [DEBRIS_BODY] = GyroCannonDebris_InitWithBarrel,
      [DEBRIS_BODY_NO_BARREL] = GyroCannonDebris_InitNoBarrel,
  };
  (sGyroCannonDebrisInits[p->work[0]])(p);
}

static void GyroCannonDebris_UpdateWithBarrel(VFX*);
static void GyroCannonDebris_UpdateNoBarrel(VFX*);

static void GyroCannonDebris_Update(VFX* p) {
  static const VFXFunc sGyroCannonDebrisUpdates[] = {
      [DEBRIS_BODY] = GyroCannonDebris_UpdateWithBarrel,
      [DEBRIS_BODY_NO_BARREL] = GyroCannonDebris_UpdateNoBarrel,
  };
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sGyroCannonDebrisUpdates[p->work[0]])(p);
}

static void GyroCannonDebris_DieWithBarrel(VFX*);
static void GyroCannonDebris_DieNoBarrel(VFX*);

static void GyroCannonDebris_Die(VFX* p) {
  static const VFXFunc sGyroCannonDebrisDies[] = {
      [DEBRIS_BODY] = GyroCannonDebris_DieWithBarrel,
      [DEBRIS_BODY_NO_BARREL] = GyroCannonDebris_DieNoBarrel,
  };
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sGyroCannonDebrisDies[p->work[0]])(p);
}

static void GyroCannonDebris_InitWithBarrel(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 1));
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(1) / 4;
    UNK_COORD(p)->x = -2;
  } else {
    VELOCITY(p)->x = -PIXEL(1) / 4;
    UNK_COORD(p)->x = 2;
  }
  VELOCITY(p)->y = PIXEL(1) / 4;
  UNK_COORD(p)->y = -2;
  p->work[2] = 32;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  GyroCannonDebris_Update(p);
}

static void GyroCannonDebris_InitNoBarrel(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 8));
  VELOCITY(p)->y = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  GyroCannonDebris_Update(p);
}

// 砲身の付いた本体, 斜め下へずれながら減速し, 止まったところで爆発する
static void GyroCannonDebris_UpdateWithBarrel(VFX* p) {
  UpdateSpriteAnimation(p);
  VELOCITY(p)->x += UNK_COORD(p)->x;
  VELOCITY(p)->y += UNK_COORD(p)->y;
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (p->work[2]-- == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    GyroCannonDebris_Die(p);
  }
}

// 砲身の取れた本体, 落ちていき床に着いたら爆発する
static void GyroCannonDebris_UpdateNoBarrel(VFX* p) {
  UpdateSpriteAnimation(p);
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(10))) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    GyroCannonDebris_Die(p);
  }
}

// 本体が砕けて 2 つの破片を飛ばし, 煙と爆発音を出して消える
static void GyroCannonDebris_DieWithBarrel(VFX* p) {
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[2], 0, ((p->flags & X_FLIP) ? X_FLIP : 0) | ((p->flags & X_FLIP) != 0));
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[3], 0, ((p->flags & X_FLIP) ? X_FLIP : 0) | ((p->flags & X_FLIP) != 0));
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  if (p->flags & X_FLIP) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  } else {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  }
  PlaySound(SE_ENEMY_EXPLODE);
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 本体が砕けて 2 つの破片を飛ばし, 煙と爆発音を出して消える
static void GyroCannonDebris_DieNoBarrel(VFX* p) {
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[2], 0, ((p->flags & X_FLIP) ? X_FLIP : 0) | ((p->flags & X_FLIP) != 0));
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[3], 0, ((p->flags & X_FLIP) ? X_FLIP : 0) | ((p->flags & X_FLIP) != 0));
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  if (p->flags & X_FLIP) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  } else {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  }
  PlaySound(SE_ENEMY_EXPLODE);
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
