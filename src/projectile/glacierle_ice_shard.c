#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "tile.h"

// glacierle に関連するのは確定

static void GlacierleIceShard_Init(Projectile* p);
static void GlacierleIceShard_Update(Projectile* p);
static void GlacierleIceShard_Die(Projectile* p);

static const ProjectileFunc sGlacierleIceShardPreUpdates[1];
static const ProjectileFunc sGlacierleIceShardModes[1];
static const HitboxDef sGlacierleIceShardHitboxDefs[1];
static const u8 sGlacierleIceShardInitModes[2];
static const MotionID sGlacierleIceShardMotions[8];

const ProjectileRoutine gGlacierleIceShardRoutine = {
    [ENTITY_INIT] = (void*)GlacierleIceShard_Init,
    [ENTITY_UPDATE] = (void*)GlacierleIceShard_Update,
    [ENTITY_DIE] = (void*)GlacierleIceShard_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateGlacierleIceShard(s32 x, s32 y, s32 dx, s32 dy) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_30);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = dx, VELOCITY(p)->y = dy;
  }
}

// 0x080AA638
static void GlacierleIceShard_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void GlacierleIceShard_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGlacierleIceShardInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sGlacierleIceShardHitboxDefs, 1, GlacierleIceShard_OnHit);
  GlacierleIceShard_Update(p);
}

static void GlacierleIceShard_Update(Projectile* p) {
  (sGlacierleIceShardPreUpdates[p->mode[1]])(p);
  (sGlacierleIceShardModes[p->mode[1]])(p);
}

static void GlacierleIceShard_Die(Projectile* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void GlacierleIceShard_PreUpdateNop(Projectile* p) {}

// 重力で落ちながら進む向きに絵を合わせ, 地形に当たったら消える
static void GlacierleIceShard_Fly(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      u8 dir;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      dir = ArcTan2(VELOCITY(p)->x, VELOCITY(p)->y) >> 8;
      dir = (u8)(dir + 16) >> 5;
      SetSpriteAnimation(p, sGlacierleIceShardMotions[dir]);
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const ProjectileFunc sGlacierleIceShardPreUpdates[1] = {
    GlacierleIceShard_PreUpdateNop,
};

static const ProjectileFunc sGlacierleIceShardModes[1] = {
    GlacierleIceShard_Fly,
};

static const HitboxDef sGlacierleIceShardHitboxDefs[1] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
};

static const u8 sGlacierleIceShardInitModes[2] = {0, 0};

static const MotionID sGlacierleIceShardMotions[8] = {
    MOTION(OM089_GLACIERLE_HAND, 7),
    MOTION(OM089_GLACIERLE_HAND, 6),
    MOTION(OM089_GLACIERLE_HAND, 5),
    MOTION(OM089_GLACIERLE_HAND, 8),
    MOTION(OM089_GLACIERLE_HAND, 7),
    MOTION(OM089_GLACIERLE_HAND, 6),
    MOTION(OM089_GLACIERLE_HAND, 5),
    MOTION(OM089_GLACIERLE_HAND, 8),
};
