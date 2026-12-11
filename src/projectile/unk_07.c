#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"

typedef struct Projectile7 {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 amplitude_b4;   // 0xB4
  u8 unk_b8[12];      // 0xB8
} Projectile7;
static_assert(sizeof(Projectile7) == sizeof(Projectile));

static void Projectile7_Init(Projectile7* p);
static void Projectile7_Update(Projectile7* p);
static void Projectile7_Die(Projectile7* p);

const ProjectileRoutine gProjectile7Routine = {
    [ENTITY_INIT] = (void*)Projectile7_Init,
    [ENTITY_UPDATE] = (void*)Projectile7_Update,
    [ENTITY_DIE] = (void*)Projectile7_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateProjectile7(Coords32* c, s32 amplitude, u8 angle) {
  Projectile7* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_7);
    p->pos.x = c->x, p->pos.y = c->y;
    angle += 0x80;
    p->amplitude_b4 = amplitude;
    VELOCITY(p)->x = Q8_MUL(COS(angle), amplitude);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), amplitude);
  }
  return (void*)p;
}

static const HitboxDef sProjectile7HitboxDefs[2];

static void Projectile7_Init(Projectile7* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sProjectile7HitboxDefs[0], 0, NULL);
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 1));
  p->work[2] = 0xFF;
  (p->spr).oam.priority = 1;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  Projectile7_Update(p);
}

static void Projectile7_Update(Projectile7* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void Projectile7_Die(Projectile7* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sProjectile7HitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
};
