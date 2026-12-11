#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "tile.h"
#include "vfx.h"

// シュリンポリンの演出, 雪のステージとマグマのステージで色違いになる (palID は呼び出し側が渡す)

// Entity.work[0]
enum {
  SHRIMPORIN_POP_OUT = 0,  // 地面 (雪, マグマ) から飛び出すときのしぶき (Shrimporin_Mode6, Mode7, PopOut)
  SHRIMPORIN_SHARD,        // 撃破時に左右へ飛ぶかけら, 3つ出る (Shrimporin_Death3)
  SHRIMPORIN_BURROW,       // 地面に潜るときの縮んでいく盛り上がり (Shrimporin_BurrowSnow)
};

static const u8 sShrimporinVFXInitModes[3];

static void ShrimporinVFX_Init(VFX*);
static void ShrimporinVFX_Update(VFX*);
static void ShrimporinVFX_Die(VFX*);

const VFXRoutine gShrimporinVFXRoutine = {
    [ENTITY_INIT] = ShrimporinVFX_Init,
    [ENTITY_UPDATE] = ShrimporinVFX_Update,
    [ENTITY_DIE] = ShrimporinVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreateShrimporinPopOut(s32 x, s32 y, u8 frame) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHRIMPORIN);
    p->pos.x = x;
    p->pos.y = y;
    p->work[0] = SHRIMPORIN_POP_OUT;
    p->work[2] = frame;
  }
}

void CreateShrimporinShards(s32 x, s32 y, u8 frame) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityFirst(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_SHRIMPORIN);
      p->pos.x = x;
      p->pos.y = y;

      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = 0x180;
      VELOCITY(p)->x += (RANDOM(gRng) & 0xFF);
      if ((i & 1) != 0) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
      }

      // FAKEMATCH(staged-store)
      VELOCITY(p)->y = -0x180;
      VELOCITY(p)->y -= RANDOM(gRng) % 0x180;

      p->work[0] = SHRIMPORIN_SHARD;
      p->work[2] = frame;
    }
  }
}

void CreateShrimporinBurrow(s32 x, s32 y, u8 frame) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHRIMPORIN);
    p->pos.x = x, p->pos.y = y;
    p->work[0] = SHRIMPORIN_BURROW;
    p->work[2] = frame;
  }
}

static void ShrimporinVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sShrimporinVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->palID = p->work[2];
  ShrimporinVFX_Update(p);
}

static void ShrimporinVFX_UpdatePopOut(VFX*);
static void ShrimporinVFX_UpdateShard(VFX*);
static void ShrimporinVFX_UpdateBurrow(VFX*);

static void ShrimporinVFX_Update(VFX* p) {
  static const VFXFunc sShrimporinVFXModes[3] = {
      ShrimporinVFX_UpdatePopOut,
      ShrimporinVFX_UpdateShard,
      ShrimporinVFX_UpdateBurrow,
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sShrimporinVFXModes[p->mode[1]])(p);
}

static void ShrimporinVFX_Die(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
  return;
}

static void ShrimporinVFX_UpdatePopOut(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// 放物線を描いて落ち, 地形に着いたら消える
static void ShrimporinVFX_UpdateShard(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.5);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0 && Collision_GetAttrAt(p->pos.x, p->pos.y)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

static void ShrimporinVFX_UpdateBurrow(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).state == ANIM_NEXT_GOTO) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

static const u8 sShrimporinVFXInitModes[3] = {
    [SHRIMPORIN_POP_OUT] = 0,
    [SHRIMPORIN_SHARD] = 1,
    [SHRIMPORIN_BURROW] = 2,
};
