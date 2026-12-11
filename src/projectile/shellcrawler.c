#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "vfx.h"
#include "vfx/battle.h"

// Shellcrawler's bullet

static void Projectile43_Init(Projectile* p);
static void Projectile43_Update(Projectile* p);
static void Projectile43_Die(Projectile* p);

const ProjectileRoutine gShellcrawlerProjectileRoutine = {
    [ENTITY_INIT] = (void*)Projectile43_Init,
    [ENTITY_UPDATE] = (void*)Projectile43_Update,
    [ENTITY_DIE] = (void*)Projectile43_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};  // 0x0836D734

// 0x080B145C
void CreateProjectile43(Coords32* c, s32 dx) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_43);
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dx;
    p->work[2] = (dx > 0) ? 1 : 0;
    p->work[0] = 0;
  }
}

static const u8 sProjectile43InitModes[];

static void Projectile43_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sProjectile43InitModes[p->work[0]];
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  Projectile43_Update(p);
}

static void _Projectile43_Update(Projectile* p);

static void Projectile43_Update(Projectile* p) {
  static const ProjectileFunc sProjectile43Updates[1] = {
      _Projectile43_Update,
  };  // 0x0836D748
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sProjectile43Updates[p->mode[1]])(p);
}

static const HitboxDef sProjectile43HitboxDef[];

// 0x080B155C
static void _Projectile43_Update(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      INIT_BODY(p, sProjectile43HitboxDef, 0, NULL);
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 13));
      SET_FACING(p, p->work[2]);
      p->mode[2]++;
      p->work[3] = 85;
      p->work[2] = 6;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]--;
      if (p->work[3] == 0) {
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        return;
      }
      if (p->work[2] == 0) {
        u8 attr;
        p->pos.x += VELOCITY(p)->x;
        attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
        if (attr != 0 && !(attr & (1 << 7))) SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      } else {
        p->work[2]--;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Projectile43_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sProjectile43HitboxDef[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
};

static const u8 sProjectile43InitModes[1] = {0};  // 0x0836D77C
