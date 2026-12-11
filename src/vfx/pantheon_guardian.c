#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "vfx.h"
#include "vfx/battle.h"

// パンテオンガーディアンが斬られたときに飛ぶ上半身と, それが爆発して散る部品

// Entity.work[0]
enum {
  PGUARDIAN_DEBRIS_UPPER_BODY = 0,  // 斬られたパンテオンガーディアンの上半身, 向いている側へ飛んでから爆発して部品を出す (CreatePGuardianDebrisUpperBody)
  PGUARDIAN_DEBRIS_PART,            // 上半身が爆発して散る部品, 3 つ 1 組 (CreatePGuardianDebrisParts)
};

static void PGuardianDebris_Init(VFX*);
static void PGuardianDebris_Update(VFX*);
static void PGuardianDebris_Die(VFX*);

const VFXRoutine gPGuardianDebrisRoutine = {
    [ENTITY_INIT] = PGuardianDebris_Init,
    [ENTITY_UPDATE] = PGuardianDebris_Update,
    [ENTITY_DIE] = PGuardianDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

VFX* CreatePGuardianDebrisUpperBody(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PGUARDIAN_DEBRIS);
    p->work[0] = PGUARDIAN_DEBRIS_UPPER_BODY;
    p->owner = e;
  }
  return p;
}

void CreatePGuardianDebrisParts(Entity* e, Coords32* c) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_PGUARDIAN_DEBRIS);
      p->work[0] = PGUARDIAN_DEBRIS_PART, p->work[1] = i;
      p->owner = e;
      p->pos.x = c->x, p->pos.y = c->y;
    }
  }
}

static void PGuardianDebris_InitUpperBody(VFX*);
static void PGuardianDebris_InitPart(VFX*);

static void PGuardianDebris_Init(VFX* p) {
  static const VFXFunc sPGuardianDebrisInitializers[] = {
      PGuardianDebris_InitUpperBody,
      PGuardianDebris_InitPart,
  };
  (sPGuardianDebrisInitializers[p->work[0]])(p);
}

static void PGuardianDebris_UpdateUpperBody(VFX*);
static void PGuardianDebris_UpdatePart(VFX*);

static void PGuardianDebris_Update(VFX* p) {
  static const VFXFunc sPGuardianDebrisUpdates[] = {
      PGuardianDebris_UpdateUpperBody,
      PGuardianDebris_UpdatePart,
  };
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sPGuardianDebrisUpdates[p->work[0]])(p);
}

static void PGuardianDebris_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 親の向いている側へゆっくり飛ばす, 24 フレーム後に爆発する
static void PGuardianDebris_InitUpperBody(VFX* p) {
  Coords32* c = &p->owner->pos;
  bool8 xflip = (p->owner->flags & X_FLIP) != 0;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 5));
  UpdateSpriteAnimation(p);
  SET_FACING(p, xflip);
  p->work[1] = xflip;
  if (xflip) {
    VELOCITY(p)->x = 64;
    p->pos.x = c->x - PIXEL(8);
  } else {
    VELOCITY(p)->x = -64;
    p->pos.x = c->x + PIXEL(8);
  }
  p->pos.y = c->y - PIXEL(24);
  VELOCITY(p)->y = 0;
  p->work[2] = 24;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PGuardianDebris_Update(p);
}

static void PGuardianDebris_UpdateUpperBody(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 16;
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    CreatePGuardianDebrisParts(p->owner, &p->pos);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 部品 0, 1, 2 を左, 真上, 右に割り当てて跳ね上げる (親が左右反転していれば左右も入れ替える)
static void PGuardianDebris_InitPart(VFX* p) {
  static const MotionID sPGuardianDebrisPartMotions[3] = {
      MOTION(OM020_PANTHEON_GUARDIAN, 8),
      MOTION(OM020_PANTHEON_GUARDIAN, 7),
      MOTION(OM020_PANTHEON_GUARDIAN, 9),
  };  // 0x0836E870
  bool8 xflip = (p->owner->flags & X_FLIP) != 0;
  u32 idx = p->work[1];
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sPGuardianDebrisPartMotions[idx]);
  UpdateSpriteAnimation(p);
  SET_FACING(p, xflip);
  if (xflip) idx = 2 - idx;
  // IDIOM(plus-minus-n)
  VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
  VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF) - PIXEL(2);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PGuardianDebris_Update(p);
}

static void PGuardianDebris_UpdatePart(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  UpdateSpriteAnimation(p);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}
