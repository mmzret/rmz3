#include "entity_pool.h"
#include "global.h"
#include "palette_animation.h"
#include "vfx.h"

// コピーXの周りで光る球 (アーマー装着と, リフレクトレーザーを撃つときのチャージ)

// Entity.work[0]
enum {
  GLOW_TRANSFORM = 0,     // アーマー装着 (CopyX_Appear)
  GLOW_LASER_HORIZONTAL,  // 水平に撃つリフレクトレーザーのチャージ (CopyX_ReflectLaser)
  GLOW_LASER_DIAGONAL,    // 斜めに撃つリフレクトレーザーのチャージ (CopyX_JumpReflectLaser)
};

static void CopyXGlow_Init(VFX*);
static void CopyXGlow_Update(VFX*);
static void CopyXGlow_Die(VFX*);

const VFXRoutine gCopyXGlowRoutine = {
    [ENTITY_INIT] = (void*)CopyXGlow_Init,
    [ENTITY_UPDATE] = (void*)CopyXGlow_Update,
    [ENTITY_DIE] = (void*)CopyXGlow_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateCopyXGlow(Boss* e, u8 kind, u8 r2) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_COPYX_GLOW);
    p->owner = (void*)e;
    p->work[0] = kind, p->work[1] = r2;
  }
  return (Entity*)p;
}

static void CopyXGlow_InitTransform(VFX*);
static void CopyXGlow_InitLaserHorizontal(VFX*);
static void CopyXGlow_InitLaserDiagonal(VFX*);

static void CopyXGlow_Init(VFX* p) {
  static const VFXFunc sCopyXGlowInits[3] = {
      [GLOW_TRANSFORM] = CopyXGlow_InitTransform,
      [GLOW_LASER_HORIZONTAL] = CopyXGlow_InitLaserHorizontal,
      [GLOW_LASER_DIAGONAL] = CopyXGlow_InitLaserDiagonal,
  };

  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  (sCopyXGlowInits[p->work[0]])(p);
  CopyXGlow_Update(p);
}

static void CopyXGlow_UpdateTransform(VFX*);
static void CopyXGlow_UpdateLaserHorizontal(VFX*);
static void CopyXGlow_UpdateLaserDiagonal(VFX*);

static void CopyXGlow_Update(VFX* p) {
  static const VFXFunc sCopyXGlowUpdates[3] = {
      [GLOW_TRANSFORM] = CopyXGlow_UpdateTransform,
      [GLOW_LASER_HORIZONTAL] = CopyXGlow_UpdateLaserHorizontal,
      [GLOW_LASER_DIAGONAL] = CopyXGlow_UpdateLaserDiagonal,
  };
  (sCopyXGlowUpdates[p->work[0]])(p);
}

static void CopyXGlow_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void CopyXGlow_InitTransform(VFX* p) {
  Entity* q = p->owner;
  p->flags &= ~DISPLAY;
  SetSpriteAnimation(p, MOTION(OM097_COPYX_GLOW, 2));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  p->spr.oam.priority = 3;
  p->pos = q->pos;
  p->work[2] = 42;
}

static void CopyXGlow_InitLaserHorizontal(VFX* p) {
  Entity* q = p->owner;
  SetSpriteAnimation(p, MOTION(OM097_COPYX_GLOW, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->spr.oam.priority = 3;
  p->pos = q->pos;
  StartPaletteAnimation(PANIM_97, 0x300);
  p->work[2] = 0;
}

static void CopyXGlow_InitLaserDiagonal(VFX* p) {
  Entity* q = p->owner;
  SetSpriteAnimation(p, MOTION(OM097_COPYX_GLOW, 1));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->spr.oam.priority = 3;
  p->pos = q->pos;
  StartPaletteAnimation(PANIM_97, 0x300);
  p->work[2] = 0;
}

// work[2] フレーム待ってから音を鳴らして光り, アニメが終わったら消える
static void CopyXGlow_UpdateTransform(VFX* p) {
  if (p->mode[2] == 0) {
    if (p->work[2]-- == 0) {
      p->flags |= DISPLAY;
      UpdateSpriteAnimation(p);
      StartPaletteAnimation(PANIM_101, 0x280);
      StartPaletteAnimation(PANIM_96, 0x300);
      StepPaletteAnimation(PANIM_101);
      StepPaletteAnimation(PANIM_96);
      PlaySound(SE_UNK_11a);
      p->mode[2]++;
    }
  } else {
    UpdateSpriteAnimation(p);
    StepPaletteAnimation(PANIM_101);
    StepPaletteAnimation(PANIM_96);
    if (IsSpriteAnimEnd(p)) {
      RemovePaletteAnimation(PANIM_101);
      RemovePaletteAnimation(PANIM_96);
      SET_VFX_ROUTINE(p, ENTITY_DIE);
      CopyXGlow_Die(p);
    }
  }
}

// 点滅しながらアニメを流し, 終わるかコピーXがレーザーを構えるモーションをやめたら消える
static void CopyXGlow_UpdateLaserHorizontal(VFX* p) {
  Entity* q = p->owner;
  UpdateSpriteAnimation(p);
  StepPaletteAnimation(PANIM_97);
  p->work[2]++;
  if (p->work[2] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (IsSpriteAnimEnd(p) || MOTION_VALUE(q) != MOTION(CM179_COPY_X, 27)) {
    RemovePaletteAnimation(PANIM_97);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CopyXGlow_Die(p);
  }
}

// コピーXに付いて点滅しながらアニメを流し, 終わるかコピーXがレーザーを構えるモーションをやめたら消える
static void CopyXGlow_UpdateLaserDiagonal(VFX* p) {
  Entity* q = p->owner;
  UpdateSpriteAnimation(p);
  StepPaletteAnimation(PANIM_97);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->pos = q->pos;
  p->work[2]++;
  if (p->work[2] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (IsSpriteAnimEnd(p) || MOTION_VALUE(q) != MOTION(CM179_COPY_X, 28)) {
    RemovePaletteAnimation(PANIM_97);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CopyXGlow_Die(p);
  }
}
