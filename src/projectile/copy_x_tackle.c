#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"

// コピーXの突進系の技(スライディング,ノヴァストライク)

// Entity.work[0]
#define SLIDING 0
#define NOVA_STRIKE 1

static void CopyXTackle_Init(Projectile* p);
static void CopyXTackle_Update(Projectile* p);
static void CopyXTackle_Die(Projectile* p);

const ProjectileRoutine gCopyXTackleRoutine = {
    [ENTITY_INIT] = (void*)CopyXTackle_Init,
    [ENTITY_UPDATE] = (void*)CopyXTackle_Update,
    [ENTITY_DIE] = (void*)CopyXTackle_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080A8118
void CreateCopyXTackle(Entity* q, u8 kind, u8 unused) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_24);
    p->work[0] = kind, p->work[1] = unused;
    p->owner = q;
    p->pos = q->pos;
  }
}

static void CopyXTackle_InitSliding(Projectile* p);
static void CopyXTackle_InitNovaStrike(Projectile* p);

static void CopyXTackle_Init(Projectile* p) {
  static const ProjectileFunc sCopyXTackleInits[] = {
      [SLIDING] = CopyXTackle_InitSliding,
      [NOVA_STRIKE] = CopyXTackle_InitNovaStrike,
  };
  (sCopyXTackleInits[p->work[0]])(p);
}

static void CopyXTackle_UpdateSliding(Projectile* p);
static void CopyXTackle_UpdateNovaStrike(Projectile* p);

static void CopyXTackle_Update(Projectile* p) {
  static const ProjectileFunc sCopyXTackleUpdates[] = {
      [SLIDING] = CopyXTackle_UpdateSliding,
      [NOVA_STRIKE] = CopyXTackle_UpdateNovaStrike,
  };
  (sCopyXTackleUpdates[p->work[0]])(p);
}

static void CopyXTackle_Die(Projectile* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void CopyXTackle_InitSliding(Projectile* p) {
  static const HitboxDef sCopyXTackleSlidingHitboxDefs[2] = {
      {
       kind : HITBOX_ATTACK,
       faction : FACTION_ENEMY,
       damage : 4,
       attr : {atk : {flags : ATKFLAG_BLOCK}},
       remaining : 0,
       layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
       range : {PIXEL(8), -PIXEL(8), PIXEL(24), PIXEL(16)},
       },
      {
       kind : HITBOX_HURT,
       faction : FACTION_ENEMY,
       damage : 4,
       attr : {hurtMask : 0xFFFFFFFF},
       hitzone : 0,
       remaining : 0,
       range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
       },
  };

  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM094_COPYX_SLIDING_SPARK, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  INIT_BODY(p, sCopyXTackleSlidingHitboxDefs, 64, NULL);
  p->work[2] = 40;
  p->mode[2] = 1;
  CopyXTackle_Update(p);
}

static void CopyXTackle_UpdateSliding(Projectile* p) {
  Entity* q = p->owner;
  UpdateSpriteAnimation(p);
  p->pos.x = (p->flags & X_FLIP) ? (q->pos.x + PIXEL(28)) : (q->pos.x - PIXEL(28));
  if (((--p->work[2]) == 0xFF) || (q->mode[1] < 6) || (q->mode[1] > 8)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

// 0x080A82DC
static void CopyXTackle_InitNovaStrike(Projectile* p) {
  static const HitboxDef sCopyXTackleNovaStrikeHitboxDefs[2] = {
      {
       kind : HITBOX_ATTACK,
       faction : FACTION_ENEMY,
       damage : 4,
       attr : {atk : {flags : ATKFLAG_BLOCK}},
       remaining : 0,
       layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
       range : {PIXEL(12), PIXEL(0), PIXEL(24), PIXEL(32)},
       },
      {
       kind : HITBOX_HURT,
       faction : FACTION_ENEMY,
       damage : 4,
       attr : {hurtMask : 0xFFFFFFFF},
       hitzone : 0,
       remaining : 0,
       range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
       },
  };

  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM094_COPYX_SLIDING_SPARK, 1));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  INIT_BODY(p, sCopyXTackleNovaStrikeHitboxDefs, 64, NULL);
  p->work[2] = 40;
  p->mode[2] = 1;
  CopyXTackle_Update(p);
}

static void CopyXTackle_UpdateNovaStrike(Projectile* p) {
  Entity* q = p->owner;
  UpdateSpriteAnimation(p);
  p->pos.x = (p->flags & X_FLIP) ? (q->pos.x + PIXEL(24)) : (q->pos.x - PIXEL(24));
  p->pos.y = q->pos.y - PIXEL(26);
  if (q->mode[1] != 15) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}
