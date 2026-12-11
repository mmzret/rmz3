#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "projectile.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"

static const ProjectileFunc PTR_ARRAY_0836bb00[3];
static const ProjectileFunc PTR_ARRAY_0836bb0c[3];
static const HitboxDef sPantheonAquaModProjectileHitboxDefs[2];
static const u8 sPantheonAquaModProjectileInitModes[2];
static const MotionID sPantheonAquaModProjectileMotions[10];

static void PantheonAquaModProjectile_Init(Projectile* p);
static void PantheonAquaModProjectile_Update(Projectile* p);
static void PantheonAquaModProjectile_Die(Projectile* p);

const ProjectileRoutine gPantheonAquaModProjectileRoutine = {
    [ENTITY_INIT] = (void*)PantheonAquaModProjectile_Init,
    [ENTITY_UPDATE] = (void*)PantheonAquaModProjectile_Update,
    [ENTITY_DIE] = (void*)PantheonAquaModProjectile_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 炎の銛を 5 本出す
void CreatePAquaModFlameHarpoons(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 5; i++) {
    Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
    if (p != NULL) {
      INIT_PROJECTILE_ROUTINE(p, PROJ_21);
      p->work[0] = 0;
      p->work[2] = i;
      p->pos.x = x, p->pos.y = y;
    }
  }
}

void PantheonAquaModProjectile_OnHit(HitboxBody* _, Coords32* c1, Coords32* c2) {}

static void PantheonAquaModProjectile_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPantheonAquaModProjectileInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sPantheonAquaModProjectileHitboxDefs, 1, PantheonAquaModProjectile_OnHit);
  PantheonAquaModProjectile_Update(p);
}

static void PantheonAquaModProjectile_Update(Projectile* p) {
  (PTR_ARRAY_0836bb00[p->mode[1]])(p);
  (PTR_ARRAY_0836bb0c[p->mode[1]])(p);
}

static void PantheonAquaModProjectile_Die(Projectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

void FUN_080a5cf8(Projectile* p) {}

void FUN_080a5cfc(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonAquaModProjectileHitboxDefs[0]);
      SetSpriteAnimation(p, sPantheonAquaModProjectileMotions[p->work[2]]);
      StartPaletteAnimation(PANIM_87, (GetEntityPaletteID(p) << 5) | 0x200);
      VELOCITY(p)->x = gSineTable[(u8)(-0x40 - p->work[2] * 0x20)] * 3;
      VELOCITY(p)->y = gSineTable[(u8)(-0x80 - p->work[2] * 0x20)] * 3;
      SET_FACING(p, p->work[2] > 2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_87);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

void FUN_080a5e00(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      const MotionID* m;
      Hitbox_SetDefs(&p->body, &sPantheonAquaModProjectileHitboxDefs[1]);
      m = &sPantheonAquaModProjectileMotions[5];
      SetSpriteAnimation(p, m[p->work[2]]);
      p->work[3] = 0x30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_87);
      UpdateSpriteAnimation(p);
      if (--p->work[3] == 0) {
        p->mode[1] = 2;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

void FUN_080a5e64(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->work[3] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] & 1) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags |= DISPLAY;
      }
      if (--p->work[3] == 0) {
        RemovePaletteAnimation(PANIM_87);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

void FUN_080a5cf8(Projectile* p);

static const ProjectileFunc PTR_ARRAY_0836bb00[3] = {
    FUN_080a5cf8,
    FUN_080a5cf8,
    FUN_080a5cf8,
};

void FUN_080a5cfc(Projectile* p);
void FUN_080a5e00(Projectile* p);
void FUN_080a5e64(Projectile* p);

static const ProjectileFunc PTR_ARRAY_0836bb0c[3] = {
    FUN_080a5cfc,
    FUN_080a5e00,
    FUN_080a5e64,
};

static const HitboxDef sPantheonAquaModProjectileHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(24)},
     },
};

static const u8 sPantheonAquaModProjectileInitModes[2] = {0, 0};

static const MotionID sPantheonAquaModProjectileMotions[10] = {
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 4),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 6),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 8),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 6),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 4),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 5),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 7),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 9),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 7),
    MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 5),
};
