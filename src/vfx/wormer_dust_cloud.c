#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "world.h"

// OrWormer の出す土埃のエフェクト

static void VFX35_Init(VFX*);
static void VFX35_Update(VFX*);
static void VFX35_Die(VFX*);

const VFXRoutine gOrWormerDustCloudRoutine = {
    [ENTITY_INIT] = (VFXFunc)VFX35_Init,
    [ENTITY_UPDATE] = (VFXFunc)VFX35_Update,
    [ENTITY_DIE] = (VFXFunc)VFX35_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreateWormerDustCloud(s32 x, s32 y, u8 pal) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ORWORMER_DUST_CLOUD);
    p->work[0] = 0, p->work[2] = pal;
    p->pos.x = x;
    p->pos.y = y;
  }
}

static const u8 sVFX35InitModes[];

static void VFX35_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sVFX35InitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  VFX35_Update(p);
}

static void _VFX35_Update(VFX*);

static void VFX35_Update(VFX* p) {
  static const VFXFunc sVFX35Updates[1] = {
      _VFX35_Update,
  };  // 0x0836ED9C
  (sVFX35Updates[p->mode[1]])(p);
}

static void VFX35_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static const u8 sVFX35InitModes[4] = {0, 0, 0, 0};  // 0x0836EDA0

// 0x080BBF8C
static void _VFX35_Update(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dy;
      p->palID = p->work[2];
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = (RANDOM(gRng) & 0x3FF) - PIXEL(2);

      // FAKEMATCH(staged-store)
      VELOCITY(p)->y = -PIXEL(1);
      VELOCITY(p)->y -= (RANDOM(gRng) & 0x1FF);

      SetSpriteAnimation(p, MOTION(OM044_WORMER_ROCK_DRONE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 delta;

      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);

      delta = Collision_PushOutUp(p->pos.x, p->pos.y);
      if ((delta < 0) && (VELOCITY(p)->y > 0)) {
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
