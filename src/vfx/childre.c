#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// チルドレの水しぶきと氷の破片のエフェクト

// work[0], 種類
#define CHILDRE_VFX_SPLASH 0     // 水しぶき
#define CHILDRE_VFX_ICE_SHARD 1  // 氷の破片

static const u8 sChildreVFXInitModes[2];
static const MotionID sChildreIceShardMotions[4];

static void ChildreVFX_Init(VFX*);
static void ChildreVFX_Update(VFX*);
static void ChildreVFX_Die(VFX*);

const VFXRoutine gChildreVFXRoutine = {
    [ENTITY_INIT] = (void*)ChildreVFX_Init,
    [ENTITY_UPDATE] = (void*)ChildreVFX_Update,
    [ENTITY_DIE] = (void*)ChildreVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateChildreSplash(s32 x, s32 y) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CHILDRE);
    p->work[0] = CHILDRE_VFX_SPLASH;
    p->pos.x = x, p->pos.y = y;
  }
}

// 氷が割れたときの破片を 4 つ, 左右に散らして出す
void CreateChildreIceShards(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 4; i++) {
    VFX* p = AllocEntityFirst(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_CHILDRE);
      p->work[0] = CHILDRE_VFX_ICE_SHARD, p->work[1] = i;
      p->pos.x = x, p->pos.y = y;
    }
  }
}

static void ChildreVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sChildreVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  ChildreVFX_Update(p);
}

static void ChildreVFX_Splash(VFX*);
static void ChildreVFX_IceShard(VFX*);

static void ChildreVFX_Update(VFX* p) {
  static const VFXFunc sChildreVFXUpdates[2] = {
      ChildreVFX_Splash,
      ChildreVFX_IceShard,
  };
  (sChildreVFXUpdates[p->mode[1]])(p);
}

static void ChildreVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void ChildreVFX_Splash(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM038_UNK, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 跳ね上がって点滅しながら落ち, 地形に当たったら消える
static void ChildreVFX_IceShard(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      SetSpriteAnimation(p, sChildreIceShardMotions[p->work[1]]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(p->work[1] - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF) - PIXEL(2);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(1) / 4;
      _FUN_0801779c(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) && VELOCITY(p)->y > 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const u8 sChildreVFXInitModes[2] = {0, 1};

static const MotionID sChildreIceShardMotions[4] = {
    MOTION(OM037_EAR_SHOT, 3),
    MOTION(OM037_EAR_SHOT, 4),
    MOTION(OM037_EAR_SHOT, 5),
    MOTION(OM037_EAR_SHOT, 5),
};
