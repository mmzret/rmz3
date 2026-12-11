#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// ブリザック・スタグロフ戦の VFX (冷気と, 砕け散る氷の破片)

// Entity.work[0]
enum {
  BLIZZACK_CHILL = 0,  // 冷気 (OM099_BLIZZACK_CHILL), work[1] で anim 0 (小さなもや) か 1 (大きな雲) を選ぶ
  BLIZZACK_ICE_SHARD,  // 砕け散る氷の破片 (OM098_BLIZZACK_ICE anim 3..6), work[1] で絵を選ぶ
};

static void BlizzackVFX_Init(VFX*);
static void BlizzackVFX_Update(VFX*);
static void BlizzackVFX_Die(VFX*);

const VFXRoutine gBlizzackVFXRoutine = {
    [ENTITY_INIT] = (void*)BlizzackVFX_Init,
    [ENTITY_UPDATE] = (void*)BlizzackVFX_Update,
    [ENTITY_DIE] = (void*)BlizzackVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateBlizzackParticle(Coords32* c, u8 kind, u8 variant, s16 dx, s16 dy) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BLIZZACK);
    p->work[0] = kind, p->work[1] = variant;
    VELOCITY(p)->x = dx, VELOCITY(p)->y = dy;
    p->pos = *c;
  }
}

static void BlizzackVFX_InitChill(VFX*);
static void BlizzackVFX_InitIceShard(VFX*);

static void BlizzackVFX_Init(VFX* p) {
  if (p->work[0] == BLIZZACK_CHILL) {
    BlizzackVFX_InitChill(p);
  } else {
    BlizzackVFX_InitIceShard(p);
  }
}

static void BlizzackVFX_UpdateChill(VFX*);
static void BlizzackVFX_UpdateIceShard(VFX*);

static void BlizzackVFX_Update(VFX* p) {
  if (p->work[0] == BLIZZACK_CHILL) {
    BlizzackVFX_UpdateChill(p);
  } else {
    BlizzackVFX_UpdateIceShard(p);
  }
}

static void BlizzackVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void BlizzackVFX_InitChill(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM099_BLIZZACK_CHILL, 0) | p->work[1]);
  SET_FACING(p, VELOCITY(p)->x > 0);
  BlizzackVFX_Update(p);
}

// 進む向きに合わせて反転するが, work[1] が 1 の破片だけは向きが逆になる
static void BlizzackVFX_InitIceShard(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 3) + p->work[1]);
  if (p->work[1] != 1) {
    SET_FACING(p, VELOCITY(p)->x > 0);
  } else {
    SET_FACING(p, VELOCITY(p)->x <= 0);
  }
  p->work[2] = 0;
  PlaySound(SE_ICE_BREAK);
  BlizzackVFX_Update(p);
}

// 速度のまま流れ, アニメが一巡したら消える
static void BlizzackVFX_UpdateChill(VFX* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if ((p->motion).state == ANIM_NEXT_GOTO) {
    p->flags &= ~DISPLAY;
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 点滅しながら落ち, 地形に当たったら消える
static void BlizzackVFX_UpdateIceShard(VFX* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (p->work[2]++ & 1) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}
