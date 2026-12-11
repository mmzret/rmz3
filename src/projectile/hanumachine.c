#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "trig.h"
#include "world_collision.h"

// Hanumachine
typedef struct HanumachineProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 origin;    // 0xB4, 飛び始めた位置, 後を追う弾はここから飛ぶ
  u8 unk_bc[8];       // 0xBC
} HanumachineProjectile;
static_assert(sizeof(HanumachineProjectile) == sizeof(Projectile));

typedef void (*HanumachineProjectileFunc)(HanumachineProjectile*);
static const HitboxDef sHanumachineProjHitboxDefs[2];

static void HanumachineProj_Init(HanumachineProjectile*);
static void HanumachineProj_Update(HanumachineProjectile*);
static void HanumachineProj_Die(HanumachineProjectile*);

const ProjectileRoutine gHanumachineProjectileRoutine = {
    [ENTITY_INIT] = (void*)HanumachineProj_Init,
    [ENTITY_UPDATE] = (void*)HanumachineProj_Update,
    [ENTITY_DIE] = (void*)HanumachineProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateHanumachineProj(Entity* e, u8 kind, u8 param) {
  HanumachineProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_36);
    p->work[0] = kind, p->work[1] = param;
    p->owner = e;
    p->pos = e->pos;
  }
}

void CreateHanumachineProj2(Entity* e, u8 kind, u8 param) {
  HanumachineProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_36);
    p->work[0] = kind, p->work[1] = param;
    p->owner = e;
    p->pos = e->pos;
  }
}

static void HanumachineProj_InitTailFire(HanumachineProjectile* p);
static void HanumachineProj_InitTailFireTrail(HanumachineProjectile* p);
static void HanumachineProj_InitKind2(HanumachineProjectile* p);
static void HanumachineProj_InitKind3(HanumachineProjectile* p);

static void HanumachineProj_Init(HanumachineProjectile* p) {
  static const HanumachineProjectileFunc sHanumachineProjInits[4] = {
      HanumachineProj_InitTailFire,
      HanumachineProj_InitTailFireTrail,
      HanumachineProj_InitKind2,
      HanumachineProj_InitKind3,
  };
  (sHanumachineProjInits[p->work[0]])(p);
}

static void HanumachineProj_TailFire(HanumachineProjectile* p);
static void HanumachineProj_TailFireTrail(HanumachineProjectile* p);
void HanumachineProj_UpdateKind2(HanumachineProjectile* p);
void HanumachineProj_UpdateKind3(HanumachineProjectile* p);

static void HanumachineProj_Update(HanumachineProjectile* p) {
  static const HanumachineProjectileFunc sHanumachineProjUpdates[4] = {
      HanumachineProj_TailFire,
      HanumachineProj_TailFireTrail,
      HanumachineProj_UpdateKind2,
      HanumachineProj_UpdateKind3,
  };
  (sHanumachineProjUpdates[p->work[0]])(p);
}

static void HanumachineProj_Die(HanumachineProjectile* p) {
  p->flags &= ~DISPLAY;
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// テイルファイアの弾, 角度の向きへ速さを決め, 後を追う残像を 3 つ出す
static void HanumachineProj_InitTailFire(HanumachineProjectile* p) {
  s32 angle;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 0));
  INIT_BODY(p, sHanumachineProjHitboxDefs, 1, NULL);
  VELOCITY(p)->x = Q8_MUL(COS(angle = p->work[1] + 0xC0), PIXEL(3.5));
  VELOCITY(p)->y = Q8_MUL(SIN(angle), PIXEL(3.5));
  p->pos.x += VELOCITY(p)->x * 8;
  p->pos.y += VELOCITY(p)->y * 8;
  (p->origin).x = p->pos.x;
  (p->origin).y = p->pos.y;
  CreateHanumachineProj2((Entity*)p, 1, 3);
  CreateHanumachineProj2((Entity*)p, 1, 6);
  CreateHanumachineProj2((Entity*)p, 1, 9);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  HanumachineProj_Update(p);
}

static void HanumachineProj_TailFire(HanumachineProjectile* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    EXIT_BODY(p);
  }
}

static void HanumachineProj_InitTailFireTrail(HanumachineProjectile* p) {
  HanumachineProjectile* q = (HanumachineProjectile*)p->owner;
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 1));
  p->renderPrio = 9;
  VELOCITY(p)->x = VELOCITY(q)->x;
  VELOCITY(p)->y = VELOCITY(q)->y;
  p->pos.x = (q->origin).x;
  p->pos.y = (q->origin).y;
  (p->origin).x = p->pos.x;
  (p->origin).y = p->pos.y;
  p->work[3] = p->work[1];
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  HanumachineProj_Update(p);
}

static void HanumachineProj_TailFireTrail(HanumachineProjectile* p) {
  UpdateSpriteAnimation(p);
  if (p->work[3] != 0) {
    if (--p->work[3] == 0) {
      p->flags |= DISPLAY;
    }
  } else {
    p->work[2]++;
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
    if ((p->work[2] & 3) > 1) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void HanumachineProj_InitKind2(HanumachineProjectile* p) {
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 5));
  UpdateSpriteAnimation(p);
  p->angle = 0;
  SET_FACING(p, p->work[1]);
  p->work[2] = 0, p->work[3] = 0;
  if (p->flags & X_FLIP) {
    p->work[3] -= 4;
  } else {
    p->work[3] += 4;
  }
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  HanumachineProj_Update(p);
}

void HanumachineProj_UpdateKind2(HanumachineProjectile* p) {
  UpdateSpriteAnimation(p);
  p->work[2] += p->work[3];
  p->angle = p->work[2];
  if (IsSpriteAnimEnd(p)) SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
}

static void HanumachineProj_InitKind3(HanumachineProjectile* p) {
  Entity* hanu = p->owner;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 6));
  SET_FACING(p, (hanu->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(10);
  } else {
    p->pos.x -= PIXEL(10);
  }
  p->pos.y += PIXEL(16);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  HanumachineProj_Update(p);
}

void HanumachineProj_UpdateKind3(HanumachineProjectile* p) {
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
}

static const HitboxDef sHanumachineProjHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};
