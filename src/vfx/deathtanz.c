#include "entity_pool.h"
#include "global.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"

// デスタンツの変身の光と壊れた鎌の破片のエフェクト

static void DeathtanzVFX_Init(VFX*);
static void DeathtanzVFX_Update(VFX*);
static void DeathtanzVFX_Die(VFX*);

const VFXRoutine gDeathtanzVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)DeathtanzVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)DeathtanzVFX_Update,
    [ENTITY_DIE] = (VFXFunc)DeathtanzVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

// Entity.work[0]
enum {
  DEATHTANZ_VFX_TRANSFORM_SPARKLE = 0,
  DEATHTANZ_VFX_SCYTHE_SHARD,
};

void CreateDeathtanzTransformSparkle(s32 x, s32 y) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEATHTANZ);
    p->pos.x = x, p->pos.y = y;
    p->work[0] = DEATHTANZ_VFX_TRANSFORM_SPARKLE;
  }
}

void CreateDeathtanzScytheShards(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityFirst(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEATHTANZ);
      p->work[0] = DEATHTANZ_VFX_SCYTHE_SHARD, p->work[1] = i;
      p->pos.x = x, p->pos.y = y;
    }
  }
}

static const u8 sDeathtanzVFXInitModes[];

static void DeathtanzVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sDeathtanzVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  DeathtanzVFX_Update(p);
}

static void DeathtanzVFX_TransformSparkle(VFX*);
static void DeathtanzVFX_ScytheShard(VFX*);

static void DeathtanzVFX_Update(VFX* p) {
  static const VFXFunc sDeathtanzVFXUpdates[2] = {
      [DEATHTANZ_VFX_TRANSFORM_SPARKLE] = DeathtanzVFX_TransformSparkle,
      [DEATHTANZ_VFX_SCYTHE_SHARD] = DeathtanzVFX_ScytheShard,
  };  // 0x0836EED4
  (sDeathtanzVFXUpdates[p->mode[1]])(p);
}

static void DeathtanzVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void DeathtanzVFX_TransformSparkle(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM055_DEATHTANZ_PROJECTILE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
    default: {
      break;
    }
  }
}

static const u8 sDeathtanzVFXInitModes[2] = {0, 1};

static void DeathtanzVFX_ScytheShard(VFX* p) {
  static const MotionID sDeathtanzScytheShardMotions[3] = {
      MOTION(CM167_DEATHTANZ, 58),
      MOTION(CM167_DEATHTANZ, 59),
      MOTION(CM167_DEATHTANZ, 59),
  };  // 0x0836EEDE

  u8 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      u32 dx;
      p->flags |= DISPLAY;
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, sDeathtanzScytheShardMotions[idx]);
      // IDIOM(plus-minus-n)
      dx = PIXEL(idx - 1);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = dx + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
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
      VELOCITY(p)->y += PIXEL(0.25);
      _FUN_0801779c(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) && (VELOCITY(p)->y > 0)) {
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    default: {
      break;
    }
  }
}
