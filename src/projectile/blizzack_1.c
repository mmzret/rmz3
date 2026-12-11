#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "random.h"
#include "tile.h"

// Blizzack のホーンミサイル (飛ばした氷の角)

static void BlizzackHornMissile_Init(Projectile* p);
static void BlizzackHornMissile_Update(Projectile* p);
static void BlizzackHornMissile_Die(Projectile* p);

void CreateBlizzackParticle(Coords32*, u8, u8, s16, s16);
static const HitboxDef sBlizzackHornMissileHitboxDefs[2];
static const s32 sBlizzackHornOffsetsX[4];
static const s32 sBlizzackHornSpeedsX[8];
static const s32 sBlizzackHornSpeedsY[8];

const ProjectileRoutine gBlizzackHornMissileRoutine = {
    [ENTITY_INIT] = (void*)BlizzackHornMissile_Init,
    [ENTITY_UPDATE] = (void*)BlizzackHornMissile_Update,
    [ENTITY_DIE] = (void*)BlizzackHornMissile_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080AA7A8
Entity* CreateBlizzackHornMissile(Entity* q, u8 kind1, u8 kind2) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_31);
    p->work[0] = kind1, p->work[1] = kind2;
    p->owner = (void*)q;
    (p->pos) = q->pos;
    return (void*)p;
  }
  return NULL;
}

// 4 本の角を, 何本目かで決まる位置と速さで Blizzack の頭から飛ばし始める
static void BlizzackHornMissile_Init(Projectile* p) {
  Entity* q = (Entity*)p->owner;
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM100_BLIZZACK_HORNS, 15));
  INIT_BODY(p, &sBlizzackHornMissileHitboxDefs[0], 64, NULL);
  SET_FACING(p, FALSE);
  p->pos = q->pos;
  if (q->flags & X_FLIP) {
    p->pos.x = q->pos.x + sBlizzackHornOffsetsX[p->work[1] & 3];
    VELOCITY(p)->x = sBlizzackHornSpeedsX[p->work[1]];
  } else {
    p->pos.x = q->pos.x - sBlizzackHornOffsetsX[p->work[1] & 3];
    VELOCITY(p)->x = -sBlizzackHornSpeedsX[p->work[1]];
  }
  p->pos.y = q->pos.y - PIXEL(48);
  VELOCITY(p)->y = sBlizzackHornSpeedsY[p->work[1]];
  p->work[3] = (ArcTan2(VELOCITY(p)->x, VELOCITY(p)->y) + 0x4000) >> 8;
  p->angle = p->work[3];
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  BlizzackHornMissile_Update(p);
}

// 放物線を描いて飛び, 向きを進む方へ合わせる, 地形に当たったら氷の破片を散らして消える
static void BlizzackHornMissile_Update(Projectile* p) {
  UpdateSpriteAnimation(p);
  p->work[3] = (ArcTan2(VELOCITY(p)->x, VELOCITY(p)->y) + 0x4000) >> 8;
  p->angle = p->work[3];
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    CreateBlizzackParticle(&p->pos, 1, 1, (RANDOM(gRng) & 0xFF) + 0x100, -((RANDOM(gRng) & 0x3FF) + 0x100));
    CreateBlizzackParticle(&p->pos, 1, 3, -((RANDOM(gRng) & 0xFF) + 0x100), -((RANDOM(gRng) & 0x3FF) + 0x100));
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void BlizzackHornMissile_Die(Projectile* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sBlizzackHornMissileHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static const s32 sBlizzackHornOffsetsX[4] = {PIXEL(8), PIXEL(8), PIXEL(32), PIXEL(32)};

static const s32 sBlizzackHornSpeedsX[8] = {
    0x140,
    0x180,
    0x200,
    0x280,
    0xA0,
    0xC0,
    0x100,
    0x140,
};

static const s32 sBlizzackHornSpeedsY[8] = {
    -0x600,
    -0x500,
    -0x400,
    -0x300,
    -0xC00,
    -0xA00,
    -0x800,
    -0x600,
};
