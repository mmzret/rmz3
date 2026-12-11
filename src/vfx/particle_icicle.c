#include "entity_pool.h"
#include "global.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"

// グラチャー・レ・カクタンク戦でのつらら が砕ける時のパーティクル

static void IcicleParticle_Init(VFX*);
static void IcicleParticle_Update(VFX*);
static void IcicleParticle_Die(VFX*);

const VFXRoutine gIcicleParticleRoutine = {
    [ENTITY_INIT] = (VFXFunc)IcicleParticle_Init,
    [ENTITY_UPDATE] = (VFXFunc)IcicleParticle_Update,
    [ENTITY_DIE] = (VFXFunc)IcicleParticle_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

// 0x080C0F2C
void CreateIcicleParticle(s32 x, s32 y, s32 dy) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ICICLE_PARTICLE);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->y = dy;
  }
}

static const u8 sIcicleParticleInitModes[];

static void IcicleParticle_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sIcicleParticleInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  IcicleParticle_Update(p);
}

static void IcicleParticle_Fall(VFX*);

static void IcicleParticle_Update(VFX* p) {
  static const VFXFunc sIcicleParticleUpdates[1] = {
      IcicleParticle_Fall,
  };
  (sIcicleParticleUpdates[p->mode[1]])(p);
}

static void IcicleParticle_Die(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
  return;
}

static const MotionID sIcicleParticleMotions[];

// 散らばって点滅しながら落ち, 地形に当たるか画面から離れたら消える
static void IcicleParticle_Fall(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y += RANDOM(gRng) & 0xFF;
      SetSpriteAnimation(p, sIcicleParticleMotions[RANDOM(gRng) % 3]);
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
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const u8 sIcicleParticleInitModes[2] = {0, 0};  // 0x0836F1E4

static const MotionID sIcicleParticleMotions[3] = {
    MOTION(OM090_ICICLE, 8),
    MOTION(OM090_ICICLE, 9),
    MOTION(OM090_ICICLE, 10),
};  // 0x0836F1E6
