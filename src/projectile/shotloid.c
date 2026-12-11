#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "vfx.h"
#include "vfx/battle.h"

// Shotloid (巨大エレベーターに出現) の弾

static void Projectile42_Init(Projectile* p);
static void Projectile42_Update(Projectile* p);
static void Projectile42_Die(Projectile* p);

const ProjectileRoutine gShotloidProjectileRoutine = {
    [ENTITY_INIT] = (void*)Projectile42_Init,
    [ENTITY_UPDATE] = (void*)Projectile42_Update,
    [ENTITY_DIE] = (void*)Projectile42_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};  // 0x0836D6FC

// Shotloid の腕から投げる爆弾を (x, y) に速度 (dx, dy) で作る, fromElevator はエレベーターから出てきた本体のものか
void CreateShotloidBomb(s32 x, s32 y, s32 dx, s32 dy, u8 fromElevator) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_42);
    p->work[0] = fromElevator;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = dx, VELOCITY(p)->y = dy;
  }
}

// 0x080B1298
static void Projectile42_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static const u8 u8_ARRAY_0836d730[4];
static const HitboxDef sProjectile42HitboxDef;

static void Projectile42_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = u8_ARRAY_0836d730[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sProjectile42HitboxDef, 1, Projectile42_OnHit);
  Projectile42_Update(p);
}

static void FUN_080b13d8(Projectile* _);
static void _Projectile42_Update(Projectile* p);

static void Projectile42_Update(Projectile* p) {
  static const ProjectileFunc sProjectile42Updates1[] = {
      FUN_080b13d8,
  };
  static const ProjectileFunc sProjectile42Updates2[] = {
      _Projectile42_Update,
  };

  if ((p->work[0] == 0) && FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sProjectile42Updates1[p->mode[1]])(p);
  (sProjectile42Updates2[p->mode[1]])(p);
}

static void Projectile42_Die(Projectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void FUN_080b13d8(Projectile* _) {}

// 0x080B13DC
static void _Projectile42_Update(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || (((p->body).status & BODY_STATUS_HIT))) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const HitboxDef sProjectile42HitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 4,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
};

static const u8 u8_ARRAY_0836d730[4] = {0, 0, 0, 0};  // 0x0836D730
