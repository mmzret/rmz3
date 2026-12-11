#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "vfx.h"
#include "vfx/battle.h"

static const HitboxDef sGrandCannonBombHitboxDef;

static void GrandCannonBomb_Init(Projectile* p);
static void GrandCannonBomb_Update(Projectile* p);
static void GrandCannonBomb_Die(Projectile* p);

const ProjectileRoutine gGrandCannonBombRoutine = {
    [ENTITY_INIT] = (void*)GrandCannonBomb_Init,
    [ENTITY_UPDATE] = (void*)GrandCannonBomb_Update,
    [ENTITY_DIE] = (void*)GrandCannonBomb_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateGrandCannonBomb(Coords32* c, s32 amplitude, u8 angle) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_3);
    p->pos.x = c->x;
    p->pos.y = c->y;
    VELOCITY(p)->x = Q8_MUL(COS(angle), amplitude);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), amplitude);
  }
}

static void GrandCannonBomb_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sGrandCannonBombHitboxDef, 1, NULL);
  GrandCannonBomb_Update(p);
}

static void _parabolaGrandcannonBomb(Projectile* p);  // グランドキャノンの砲弾が放物線を描いて飛ぶ処理

static void GrandCannonBomb_Update(Projectile* p) {
  static const ProjectileFunc sGrandCannonBombUpdates[1] = {
      _parabolaGrandcannonBomb,
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sGrandCannonBombUpdates[p->mode[1]])(p);
}

static void GrandCannonBomb_Die(Projectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void _parabolaGrandcannonBomb(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM007_GRAND_CANNON, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & 4)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const HitboxDef sGrandCannonBombHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_NEUTRAL,
  damage : 3,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
};
