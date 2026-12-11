#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/battle.h"

// メガミルパの VFX (穴から飛ぶ砂利と, 倒された体が砕けた破片)

// Entity.work[0]
enum {
  MEGAMILPA_GRAVEL = 0,  // 穴から飛ぶ砂利 (OM005_GRAVEL), 速度は呼び出し側が渡す (Megamilpa_KickUpDirt)
  MEGAMILPA_SHARD,       // 倒された本体や節が地面で砕けた 4 つの破片 (CM160_MEGAMILPA anim 17..20), work[1] で絵を選ぶ (Megamilpa_Die, メガミルパの節)
};

static const u8 sMegamilpaVFXInitModes[2];

static void MegamilpaVFX_Init(VFX*);
static void MegamilpaVFX_Update(VFX*);
static void MegamilpaVFX_Die(VFX*);

const VFXRoutine gMegamilpaVFXRoutine = {
    [ENTITY_INIT] = (void*)MegamilpaVFX_Init,
    [ENTITY_UPDATE] = (void*)MegamilpaVFX_Update,
    [ENTITY_DIE] = (void*)MegamilpaVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080B6E84
VFX* CreateMegamilpaGravel(Coords32* c, Coords32* d) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MEGAMILPA);
    p->pos = *c;
    (*VELOCITY(p)) = *d;
    p->work[0] = MEGAMILPA_GRAVEL;
  }
  return p;
}

void CreateMegamilpaShards(Entity* e, Coords32* c) {
  s32 i;
  for (i = 0; i < 4; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_MEGAMILPA);
      p->work[0] = MEGAMILPA_SHARD, p->work[1] = i;
      p->owner = (void*)e;
      p->pos.x = c->x, p->pos.y = c->y;
    }
  }
}

static void MegamilpaVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMegamilpaVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == MEGAMILPA_SHARD) {
    SetSpriteTableChara(p);
  }
  MegamilpaVFX_Update(p);
}

static void MegamilpaVFX_UpdateGravel(VFX*);
static void MegamilpaVFX_UpdateShard(VFX*);

static void MegamilpaVFX_Update(VFX* p) {
  static const VFXFunc sMegamilpaVFXUpdates[] = {
      MegamilpaVFX_UpdateGravel,
      MegamilpaVFX_UpdateShard,
  };
  (sMegamilpaVFXUpdates[p->mode[1]])(p);
}

static void MegamilpaVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static const MotionID sMegamilpaVFXGravelMotions[3];
static const MotionID sMegamilpaVFXShardMotions[4];

// 重力で落ち, 落ちながら地形に当たったら消える
static void MegamilpaVFX_UpdateGravel(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      const MotionID* m = sMegamilpaVFXGravelMotions;
      SetSpriteAnimation(p, m[RANDOM(gRng) % 3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > 0 && Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 本体の向きに合わせて左右に散って点滅しながら落ち, 地形に当たったら煙を出して消える
static void MegamilpaVFX_UpdateShard(VFX* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  bool8 yflip = ((p->owner)->flags & Y_FLIP) != 0;
  u32 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, xflip);
      SET_YFLIP(p, yflip);
      SetSpriteAnimation(p, sMegamilpaVFXShardMotions[idx]);
      if (xflip) idx = 2 - idx;
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF) - PIXEL(3);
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
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const u8 sMegamilpaVFXInitModes[2] = {0, 1};

static const MotionID sMegamilpaVFXGravelMotions[3] = {
    MOTION(OM005_GRAVEL, 0),
    MOTION(OM005_GRAVEL, 1),
    MOTION(OM005_GRAVEL, 2),
};

static const MotionID sMegamilpaVFXShardMotions[4] = {
    MOTION(CM160_MEGAMILPA, 17),
    MOTION(CM160_MEGAMILPA, 18),
    MOTION(CM160_MEGAMILPA, 19),
    MOTION(CM160_MEGAMILPA, 20),
};
