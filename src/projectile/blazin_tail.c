#include "projectile/blazin_tail.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"

typedef void (*BlazinTailFunc)(BlazinTail*);

static const HitboxDef sBlazinTailHitboxDefs[2];

static void BlazinTail_Init(BlazinTail* p);
static void BlazinTail_Update(BlazinTail* p);
static void BlazinTail_Die(BlazinTail* p);

static void BlazinTail_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

const ProjectileRoutine gBlazinTailRoutine = {
    [ENTITY_INIT] = (void*)BlazinTail_Init,
    [ENTITY_UPDATE] = (void*)BlazinTail_Update,
    [ENTITY_DIE] = (void*)BlazinTail_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

BlazinTail* createBlazinTail(Entity* e, s32 hp) {
  BlazinTail* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_10);
    p->work[0] = 0;
    p->owner = e;
    p->hp = hp;
  }
  return p;
}

static void BlazinTail_Init(BlazinTail* p) {
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sBlazinTailHitboxDefs[0], *((s16*)&p->hp), BlazinTail_OnHit);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  BlazinTail_Update(p);
}

static void BlazinTail_Follow(BlazinTail* p);

static void BlazinTail_Update(BlazinTail* p) {
  static const BlazinTailFunc sBlazinTailUpdates[1] = {
      BlazinTail_Follow,
  };

  if ((p->body).hp < 1) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    BlazinTail_Die(p);
    return;
  }
  p->xflip = ((p->owner)->flags & X_FLIP) ? 1 : 0;
  (sBlazinTailUpdates[p->mode[1]])(p);
}

static void BlazinTail_Die(BlazinTail* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// Blazin の位置と向きに付いていき, フィアスプリンクラーの間だけ当たり判定を切り替える
static void BlazinTail_Follow(BlazinTail* p) {
  if ((p->owner)->mode[0] > 1) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBlazinTailHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      SET_FACING(p, ((p->owner)->flags & X_FLIP) != 0);
      p->pos.x = ((p->owner)->pos).x;
      p->pos.y = ((p->owner)->pos).y;
      if ((p->owner)->mode[1] == 9) {
        Hitbox_SetDefs(&p->body, &sBlazinTailHitboxDefs[0]);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SET_FACING(p, ((p->owner)->flags & X_FLIP) != 0);
      p->pos.x = ((p->owner)->pos).x;
      p->pos.y = ((p->owner)->pos).y;
      if ((p->owner)->mode[1] != 9) {
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// セイバーかシールドブーメランで Blazin の背後から斬られたとき以外は, 体力を 1 に戻して壊れないようにする
static void BlazinTail_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  bool8 damaged = FALSE;
  BlazinTail* p = (BlazinTail*)body->owner;
  if ((body->hitAtkType == ATK_SABER) || (body->hitAtkType == ATK_SHIELD_BOOMERANG)) {
    if (p->xflip == 0) {
      if (pZero2->pos.x > p->pos.x) {
        damaged = TRUE;
      }
    } else if (p->xflip == 1) {
      if (pZero2->pos.x < p->pos.x) {
        damaged = TRUE;
      }
    }
  }
  if (!damaged) {
    (p->body).hp = 1;
  }
}

static const HitboxDef sBlazinTailHitboxDefs[2] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(22), -PIXEL(18), PIXEL(22), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(22), -PIXEL(18), PIXEL(22), PIXEL(16)},
     },
};
