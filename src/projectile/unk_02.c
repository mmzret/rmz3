#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "world.h"

// Pantheon Aqua

static const ProjectileFunc sPAquaHarpoonUpdates[1];
static const HitboxDef sPAquaHarpoonHitboxDef;

Entity* CreatePAquaVFXBubble5(Coords32*);

static void PAquaHarpoon_Init(Projectile* p);
static void PAquaHarpoon_Update(Projectile* p);
static void PAquaHarpoon_Die(Projectile* p);

const ProjectileRoutine gPAquaHarpoonRoutine = {
    [ENTITY_INIT] = (void*)PAquaHarpoon_Init,
    [ENTITY_UPDATE] = (void*)PAquaHarpoon_Update,
    [ENTITY_DIE] = (void*)PAquaHarpoon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Projectile* CreatePAquaHarpoon(Coords32* c1, Coords32* c2, u8 n) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_2);
    p->work[0] = n;
    p->pos.x = c1->x, p->pos.y = c1->y;
    UNK_COORD(p)->x = c2->x, UNK_COORD(p)->y = c2->y;
  }
  return p;
}

static void PAquaHarpoon_Init(Projectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sPAquaHarpoonHitboxDef, 1, NULL);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  p->work[2] = 0xFF;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  PAquaHarpoon_Update(p);
}

static void PAquaHarpoon_Fly(Projectile* p);

static void PAquaHarpoon_Update(Projectile* p) {
  static const ProjectileFunc sPAquaHarpoonUpdates[1] = {
      PAquaHarpoon_Fly,
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    PAquaHarpoon_Die(p);
    return;
  }
  (sPAquaHarpoonUpdates[p->mode[1]])(p);
}

static void PAquaHarpoon_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 0x0809D14C
// 水中を横に進む弾, ときどき泡を出し, 時間切れが近づくと点滅して消える
// 残差は海面の比較で gWorld.sea を読む位置だけ (原典は y - PIXEL(8) より先に読む), 命令数は同じ
// 試済: 比較の向き (>, <), (&gWorld)->sea, y を局所変数に, 差を 0 と比べる形, 未: 海面を読む別の書き方
NON_MATCH static void PAquaHarpoon_Fly(Projectile* p) {
#ifdef NONMATCHING_C
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 11));
      if (p->work[0] == 0) {
        VELOCITY(p)->x = -PIXEL(2.25);
      } else {
        VELOCITY(p)->x = PIXEL(2.25);
      }
      VELOCITY(p)->y = 0;
      p->work[2] = 120;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if ((++p->work[3] % 20 == 0) && (gWorld.sea < p->pos.y - PIXEL(8))) {
        CreatePAquaVFXBubble5(&p->pos);
      }
      if (p->work[2] < 30) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/PAquaHarpoon_Fly.inc");
#endif
}

static const HitboxDef sPAquaHarpoonHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 4,
  attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(8)},
};
