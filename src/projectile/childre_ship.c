#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "world.h"

// Sonic boom from Childre ship

static void ChildreShipSonicBoom_Init(Projectile* p);
static void ChildreShipSonicBoom_Update(Projectile* p);
static void ChildreShipSonicBoom_Die(Projectile* p);

const ProjectileRoutine gChildreShipSonicBoomRoutine = {
    [ENTITY_INIT] = (void*)ChildreShipSonicBoom_Init,
    [ENTITY_UPDATE] = (void*)ChildreShipSonicBoom_Update,
    [ENTITY_DIE] = (void*)ChildreShipSonicBoom_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080B2794
Projectile* CreateChildreShipSonicBoom(Coords32* c, u8 updown) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_47);
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = 0;
    if (updown) {
      VELOCITY(p)->y = PIXEL(3);  // 下向き
    } else {
      VELOCITY(p)->y = -PIXEL(3);  // 上向き
    }
  }
  return p;
}

static void ChildreShipSonicBoom_Init(Projectile* p) {
  static const HitboxDef sChildreShipSonicBoomHitboxDef = {
    kind : HITBOX_ATTACK,
    faction : FACTION_NEUTRAL,
    damage : 4,
    attr : {atk : {flags : ATKFLAG_ENCHANTABLE}},
    layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_NORMAL, ELEMENT_NONE)},
    range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(8)},
  };

  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sChildreShipSonicBoomHitboxDef, 0, NULL);
  SetSpriteAnimation(p, MOTION(OM183_CHILDRE_SHIP_SONIC_WAVE, 0));
  if (VELOCITY(p)->y < 0) SET_YFLIP(p, TRUE);  // 上向き
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  ChildreShipSonicBoom_Update(p);
}

static void ChildreShipSonicBoom_Update(Projectile* p) {
  UpdateSpriteAnimation(p);

  // outside of sea
  if ((p->pos.y < gWorld.sea) || (p->pos.y > PIXEL(1040))) {
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }

  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
}

static void ChildreShipSonicBoom_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}
