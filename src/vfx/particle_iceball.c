#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// 雪玉のパーティクル

static void VFX45_Init(VFX*);
static void VFX45_Update(VFX*);
static void VFX45_Die(VFX*);

const VFXRoutine gIceballParticleRoutine = {
    [ENTITY_INIT] = (VFXFunc)VFX45_Init,
    [ENTITY_UPDATE] = (VFXFunc)VFX45_Update,
    [ENTITY_DIE] = (VFXFunc)VFX45_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

// 0x080BEA24
void CreateIceballParticle2(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 2; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ICEBALL_PARTICLE);
      p->work[0] = 0;
      p->work[1] = i;
      p->pos.x = x;
      p->pos.y = y;
    }
  }
}

// 0x080BEA80
void CreateIceballParticle4(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 4; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ICEBALL_PARTICLE);
      p->work[0] = 0;
      p->work[1] = i;
      p->pos.x = x;
      p->pos.y = y;
    }
  }
}

static const u8 sVFX45InitModes[];

static void VFX45_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sVFX45InitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  VFX45_Update(p);
}

static void _VFX45_Update(VFX*);

static void VFX45_Update(VFX* p) {
  static const VFXFunc sVFX45Updates[1] = {
      _VFX45_Update,
  };
  (sVFX45Updates[p->mode[1]])(p);
}

static void VFX45_Die(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
  return;
}

static const u8 sVFX45InitModes[2] = {0, 0};  // 0x0836EFFC

// 0x080BEB54
static void _VFX45_Update(VFX* p) {
  static const MotionID sVFX45Motions[4] = {
      MOTION(OM064_ICE_BALL, 1),
      MOTION(OM064_ICE_BALL, 2),
      MOTION(OM064_ICE_BALL, 6),
      MOTION(OM064_ICE_BALL, 7),
  };  // 0x0836EFFE

  u8 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      s32 dx;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, sVFX45Motions[idx]);

      dx = (idx - 1) * PIXEL(1);

      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = dx + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -(RANDOM(gRng) & 0xFF) - PIXEL(1);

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
    default: {
      break;
    }
  }
}
