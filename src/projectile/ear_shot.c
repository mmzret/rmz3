#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "stagerun.h"

static const u8 sEarShotInitModes[4];
static const HitboxDef sEarShotHitboxDefs[4];

static void EarShot_Init(Projectile* p);
static void EarShot_Update(Projectile* p);
static void EarShot_Die(Projectile* p);

const ProjectileRoutine gEarShotRoutine = {
    [ENTITY_INIT] = (void*)EarShot_Init,
    [ENTITY_UPDATE] = (void*)EarShot_Update,
    [ENTITY_DIE] = (void*)EarShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void createEarShot(s32 x, s32 y, u8 n, bool8 is_big) {
  Projectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_11);
    p->work[0] = !!is_big;
    p->work[2] = n;
    p->pos.x = x, p->pos.y = y;
  }
}

// 0x0809F2F0
static void EarShot_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

static void EarShot_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sEarShotInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sEarShotHitboxDefs[p->work[0] == 1], 1, EarShot_OnHit);
  EarShot_Update(p);
}

static void nop_0809f3d0(Projectile* p);
static void _EarShot_Update(Projectile* p);

static void EarShot_Update(Projectile* p) {
  static const ProjectileFunc sEarShotUpdates1[1] = {
      nop_0809f3d0,
  };
  static const ProjectileFunc sEarShotUpdates2[1] = {
      _EarShot_Update,
  };
  (sEarShotUpdates1[p->mode[1]])(p);
  (sEarShotUpdates2[p->mode[1]])(p);
}

static void EarShot_Die(Projectile* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void nop_0809f3d0(Projectile* p) {}

static void _EarShot_Update(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM037_EAR_SHOT, 0));
      } else {
        SetSpriteAnimation(p, MOTION(OM037_EAR_SHOT, 1));
      }
      VELOCITY(p)->x = (p->work[2] << 11) - PIXEL(4);
      SET_FACING(p, p->work[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const HitboxDef sEarShotHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(18), PIXEL(0), PIXEL(38), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(36), PIXEL(0), PIXEL(66), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(62), PIXEL(-11), PIXEL(36), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(62), PIXEL(11), PIXEL(36), PIXEL(10)},
     },
};

static const u8 sEarShotInitModes[4] = {0, 0, 0, 0};
