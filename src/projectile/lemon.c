#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "vfx.h"
#include "vfx/battle.h"

// 敵が撃ってくる Lemon(豆)
typedef struct ProjectileLemon {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 amplitude;      // 0xB4
  u8 _[12];           // 0xB8, padding
} ProjectileLemon;
static_assert(sizeof(ProjectileLemon) == sizeof(Projectile));

extern bool8 gIsLemonCollisionRemoved;  // 0x020302BC

static const HitboxDef sLemonHitboxDefs[6];

static void Lemon_Init(ProjectileLemon*);
static void Lemon_Update(ProjectileLemon*);
static void Lemon_Die(ProjectileLemon*);

const ProjectileRoutine gLemonRoutine = {
    [ENTITY_INIT] = (void*)Lemon_Init,
    [ENTITY_UPDATE] = (void*)Lemon_Update,
    [ENTITY_DIE] = (void*)Lemon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x0809C99C
Entity* CreateLemon(Coords32* c, s32 amplitude, u8 angle) {
  ProjectileLemon* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_LEMON);
    p->pos.x = c->x, p->pos.y = c->y;
    angle += 0x80;
    p->amplitude = amplitude;
    VELOCITY(p)->x = Q8_MUL(COS(angle), amplitude);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), amplitude);
    p->work[0] = 1;
  }
  return (void*)p;
}

// 地形をすり抜ける Lemon を作る (未使用)
static Entity* Unused_CreatePiercingLemon(Coords32* c, s32 amplitude, u8 angle) {
  ProjectileLemon* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_LEMON);
    p->pos.x = c->x, p->pos.y = c->y;
    angle += 0x80;
    p->amplitude = amplitude;
    VELOCITY(p)->x = Q8_MUL(COS(angle), amplitude);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), amplitude);
    p->work[0] = 0;
  }
  return (void*)p;
}

static void Lemon_Init(ProjectileLemon* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sLemonHitboxDefs, 0, NULL);
  SetSpriteAnimation(p, MOTION(OM002_LEMON, 0));
  p->work[2] = 0xFF;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  Lemon_Update(p);
}

static void Lemon_Update(ProjectileLemon* p) {
  TileAttr r;
  UpdateSpriteAnimation(p);
  if ((p->body).status & BODY_STATUS_BLOCKED) {
    if (p->mode[1] == 0) {
      INIT_BODY(p, &sLemonHitboxDefs[2], 0, NULL);
      VELOCITY(p)->x = -(VELOCITY(p)->x * 3) / 2;
      VELOCITY(p)->y = -(VELOCITY(p)->y * 3) / 2;
      p->mode[1] = 1;
    } else if (VELOCITY(p)->y < 0) {
      PlaySound(SE_BLOCKED);
      VELOCITY(p)->x = -VELOCITY(p)->x;
    } else {
      PlaySound(SE_BLOCKED);
      VELOCITY(p)->y = -VELOCITY(p)->y;
    }
  }
  if ((p->body).status & (BODY_STATUS_CANCELED | BODY_STATUS_HIT_GUARD)) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if ((p->body).status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (p->work[0] != 0 && (r = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(r & TATTR_SOFT_PLATFORM)) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    if (p->mode[1] == 0) {
      if (p->mode[2] == 0) {
        if (gIsLemonCollisionRemoved) {
          Hitbox_SetDefs(&p->body, &sLemonHitboxDefs[4]);
          p->mode[2] = 1;
        }
      } else if (!gIsLemonCollisionRemoved) {
        Hitbox_SetDefs(&p->body, &sLemonHitboxDefs[0]);
        p->mode[2] = 0;
      }
    }
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
  }
}

static void Lemon_Die(ProjectileLemon* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sLemonHitboxDefs[6] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 0xFF,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(6), PIXEL(6)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(6), PIXEL(6)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 2,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(6), PIXEL(6)},
     },

    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(6), PIXEL(6)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     hitzone : 0xFF,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(6), PIXEL(6)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(6), PIXEL(6)},
     },
};  // 0x0836A9E0
