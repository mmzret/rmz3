#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "tile.h"

// CopyX Normal Shot

static void CopyXNormalShot_Init(Projectile* p);
static void CopyXNormalShot_Update(Projectile* p);
static void CopyXNormalShot_Die(Projectile* p);

const ProjectileRoutine gCopyXNormalShotRoutine = {
    [ENTITY_INIT] = (void*)CopyXNormalShot_Init,
    [ENTITY_UPDATE] = (void*)CopyXNormalShot_Update,
    [ENTITY_DIE] = (void*)CopyXNormalShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCopyXNormalShot(Entity* e, u8 param_2, u8 param_3) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_25);
    p->work[0] = param_2, p->work[1] = param_3;
    p->owner = (void*)e;
    (p->pos) = e->pos;
  }
}

static void CopyXNormalShot_InitKind0(Projectile* p);
static void CopyXNormalShot_InitKind1(Projectile* p);
static void CopyXNormalShot_InitKind2(Projectile* p);
static void CopyXNormalShot_InitKind3(Projectile* p);

static void CopyXNormalShot_Init(Projectile* p) {
  static const ProjectileFunc sCopyXNormalShotInits[4] = {
      CopyXNormalShot_InitKind0,
      CopyXNormalShot_InitKind1,
      CopyXNormalShot_InitKind2,
      CopyXNormalShot_InitKind3,
  };  // 0x0836BF68
  (sCopyXNormalShotInits[p->work[0]])(p);
}

static void CopyXNormalShot_Update(Projectile* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void CopyXNormalShot_Die(Projectile* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sCopyXNormalShotHitboxDefs[];

static void CopyXNormalShot_InitKind0(Projectile* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM093_COPYX_NORMAL_SHOT, 0));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(4);
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(4);
  }
  p->pos.y -= PIXEL(24);
  VELOCITY(p)->y = 0;
  INIT_BODY(p, sCopyXNormalShotHitboxDefs, 64, NULL);
  CopyXNormalShot_Update(p);
}

static void CopyXNormalShot_InitKind1(Projectile* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM093_COPYX_NORMAL_SHOT, 1));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(4);
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(4);
  }
  p->pos.y -= PIXEL(24);
  VELOCITY(p)->y = 0;
  INIT_BODY(p, &sCopyXNormalShotHitboxDefs[2], 64, NULL);
  CopyXNormalShot_Update(p);
}

static void CopyXNormalShot_InitKind2(Projectile* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM093_COPYX_NORMAL_SHOT, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = COS(32) << 2, VELOCITY(p)->y = SIN(32) << 2;
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = SIN(128 + 32) << 2, VELOCITY(p)->y = COS(32) << 2;
  }
  *(&p->angle) = 0xE0;
  p->pos.y -= PIXEL(18);
  INIT_BODY(p, &sCopyXNormalShotHitboxDefs[4], 64, NULL);
  CopyXNormalShot_Update(p);
}

static void CopyXNormalShot_InitKind3(Projectile* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM093_COPYX_NORMAL_SHOT, 1));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = COS(32) << 2, VELOCITY(p)->y = SIN(32) << 2;
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = SIN(128 + 32) << 2, VELOCITY(p)->y = COS(32) << 2;
  }
  *(&p->angle) = 0xE0;
  p->pos.y -= PIXEL(18);
  INIT_BODY(p, &sCopyXNormalShotHitboxDefs[2], 64, NULL);
  CopyXNormalShot_Update(p);
}

static const HitboxDef sCopyXNormalShotHitboxDefs[6] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 6,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};  // 0x0836BF78
