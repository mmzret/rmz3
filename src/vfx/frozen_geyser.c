#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// 凍らせた溶岩の間欠泉の氷塊が割れたときに飛び散る氷の破片 (LavaGeyser_Mode5)

static void FrozenGeyserShard_Init(VFX*);
static void FrozenGeyserShard_Update(VFX*);
static void FrozenGeyserShard_Die(VFX*);

const VFXRoutine gFrozenGeyserShardRoutine = {
    [ENTITY_INIT] = (VFXFunc)FrozenGeyserShard_Init,
    [ENTITY_UPDATE] = (VFXFunc)FrozenGeyserShard_Update,
    [ENTITY_DIE] = (VFXFunc)FrozenGeyserShard_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

static const u8 sFrozenGeyserShardInitModes[];

void CreateFrozenGeyserShards(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 4; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_FROZEN_GEYSER_SHARD);
      p->work[0] = 0, p->work[1] = i;
      p->pos.x = x, p->pos.y = y;
    }
  }
}

static void FrozenGeyserShard_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sFrozenGeyserShardInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  FrozenGeyserShard_Update(p);
}

static void FrozenGeyserShard_Fall(VFX*);

static void FrozenGeyserShard_Update(VFX* p) {
  static const VFXFunc sFrozenGeyserShardUpdates[1] = {
      FrozenGeyserShard_Fall,
  };  // 0x0836EFBC
  (sFrozenGeyserShardUpdates[p->mode[1]])(p);
}

static void FrozenGeyserShard_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static const MotionID sFrozenGeyserShardMotions[];

// 跳ね上がって点滅しながら落ち, 32 フレームで消える
static void FrozenGeyserShard_Fall(VFX* p) {
  u32 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, sFrozenGeyserShardMotions[idx]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF) - PIXEL(2);
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(1) / 4;
      _FUN_0801779c(p);
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const u8 sFrozenGeyserShardInitModes[2] = {0, 0};

static const MotionID sFrozenGeyserShardMotions[4] = {
    MOTION(OM057_GEYSER, 4),
    MOTION(OM057_GEYSER, 5),
    MOTION(OM057_GEYSER, 6),
    MOTION(OM057_GEYSER, 6),
};
