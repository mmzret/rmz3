#include "entity_pool.h"
#include "global.h"
#include "stagerun.h"
#include "vfx.h"

// デスロックが崩れたり倒れたりしたときに落ちる段の破片

static void DeathlockDebris_Init(VFX*);
static void DeathlockDebris_Update(VFX*);
static void DeathlockDebris_Die(VFX*);

const VFXRoutine gDeathlockDebrisRoutine = {
    [ENTITY_INIT] = (void*)DeathlockDebris_Init,
    [ENTITY_UPDATE] = (void*)DeathlockDebris_Update,
    [ENTITY_DIE] = (void*)DeathlockDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateDeathlockDebris(s32 x, s32 y, u8 tier, bool8 xflip) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEATHLOCK_DEBRIS);
    p->work[0] = 0, p->work[1] = tier, p->work[2] = xflip;
    p->pos.x = x, p->pos.y = y;
  }
}

static const u8 sDeathlockDebrisInitModes[2];

static void DeathlockDebris_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sDeathlockDebrisInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  DeathlockDebris_Update(p);
}

static void DeathlockDebris_UpdatePart(VFX*);

static void DeathlockDebris_Update(VFX* p) {
  static const VFXFunc sDeathlockDebrisUpdates[1] = {
      DeathlockDebris_UpdatePart,
  };
  (sDeathlockDebrisUpdates[p->mode[1]])(p);
}

static void DeathlockDebris_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static const MotionID sDeathlockDebrisMotions[6];

// 0x080C4320
// 跳ね上がって点滅しながら落ち, 画面から離れたら消える
static void DeathlockDebris_UpdatePart(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 minSpeed;
      SetSpriteAnimation(p, sDeathlockDebrisMotions[p->work[1]]);
      SET_FACING(p, p->work[2]);
      minSpeed = -PIXEL(2);
      VELOCITY(p)->y = minSpeed - (RANDOM(gRng) & 0xFF);
      VELOCITY(p)->x = minSpeed + (RANDOM(gRng) & 0x3FF);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const u8 sDeathlockDebrisInitModes[2] = {0, 0};

// 段ごとの破片の絵, work[1] (段) で引く
static const MotionID sDeathlockDebrisMotions[6] = {
    MOTION(OM116_DEATHLOCK, 9),
    MOTION(OM116_DEATHLOCK, 10),
    MOTION(OM116_DEATHLOCK, 11),
    MOTION(OM116_DEATHLOCK, 12),
    MOTION(OM116_DEATHLOCK, 13),
    MOTION(OM116_DEATHLOCK, 8),
};  // 0x0836F59E
