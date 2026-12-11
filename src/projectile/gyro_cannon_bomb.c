#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"

// GyroCannon bomb

static void Projectile8_Init(Projectile* p);
static void Projectile8_Update(Projectile* p);
static void Projectile8_Die(Projectile* p);

const ProjectileRoutine gProjectile8Routine = {
    [ENTITY_INIT] = (void*)Projectile8_Init,
    [ENTITY_UPDATE] = (void*)Projectile8_Update,
    [ENTITY_DIE] = (void*)Projectile8_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateProjectile8(s32 x, s32 y) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_8);
    p->pos.x = x, p->pos.y = y;
  }
}

static const HitboxDef sProjectile8HitboxDefs[2];

static void Projectile8_Init(Projectile* p) {
  static const HitboxDef sProjectile8HitboxDef = {
    kind : HITBOX_ATTACK,
    faction : FACTION_ENEMY,
    damage : 2,
    layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
    range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
  };

  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 9));
  SET_FACING(p, FALSE);
  INIT_BODY(p, &sProjectile8HitboxDef, 8, NULL);
  VELOCITY(p)->y = 0;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  Projectile8_Update(p);
}

static void Projectile8_Update(Projectile* p) {
  static const HitboxDef sProjectile8HitboxDef = {
    kind : HITBOX_ATTACK,
    faction : FACTION_ENEMY,
    damage : 2,
    layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
    range : {PIXEL(0), -PIXEL(12), PIXEL(26), PIXEL(28)},
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  UpdateSpriteAnimation(p);
  if (p->mode[2] == 0) {
    if (VELOCITY(p)->y < PIXEL(7)) VELOCITY(p)->y += (PIXEL(1) / 4);
    p->pos.y += VELOCITY(p)->y;
    if ((((p->body).status & BODY_STATUS_HIT)) || (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0)) {
      SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 10));
      UpdateSpriteAnimation(p);
      PlaySound(SE_UNK_35);
      Hitbox_SetDefs(&p->body, &sProjectile8HitboxDef);
      p->mode[2]++;
    }
  } else {
    if ((p->motion).cmdIdx == 2) {
      EXIT_BODY(p);
    }
    if (IsSpriteAnimEnd(p)) {
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      Projectile8_Die(p);
    }
  }
}

static void Projectile8_Die(Projectile* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}
