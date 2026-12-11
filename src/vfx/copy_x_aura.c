#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// コピーXの後ろで脈打つオーラ (本体の絵を単色で写して拡大縮小する)

static void CopyXAura_Init(VFX*);
static void CopyXAura_Update(VFX*);
static void CopyXAura_Die(VFX*);

const VFXRoutine gCopyXAuraRoutine = {
    [ENTITY_INIT] = (VFXFunc)CopyXAura_Init,
    [ENTITY_UPDATE] = (VFXFunc)CopyXAura_Update,
    [ENTITY_DIE] = (VFXFunc)CopyXAura_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

VFX* CreateCopyXAura(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_COPYX_AURA);
    p->work[0] = 0;
    p->work[1] = 0;
    p->owner = e;
  }
  return p;
}

static void CopyXAura_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Affine(p);
  p->renderPrio = 25;
  ForceEntityPalette(p, 13);
  p->flags |= DISPLAY;
  p->work[3] = 0x80;
  CopyXAura_Update(p);
}

// コピーXに重ねて拡大率を脈打たせ, コピーXが更新中でなくなるか work[1] を立てられたら消える
static void CopyXAura_Update(VFX* p) {
  Entity* copyx = p->owner;
  u16 mag;
  p->pos.x = copyx->pos.x;
  p->pos.y = copyx->pos.y;
  p->work[3] += 8;
  mag = ((COS(p->work[3]) + Q8(1)) >> 3) & ~7;
  (p->spr).mag.x = mag + Q8(1), (p->spr).mag.y = mag + Q8(1);
  (p->spr).oam.tileNum = (copyx->spr).oam.tileNum;
  (p->spr).sprites = (copyx->spr).sprites;
  (p->spr).spriteIdx = (copyx->spr).spriteIdx;
  SET_FACING(p, (copyx->flags & X_FLIP) != 0);
  if (copyx->mode[0] > ENTITY_UPDATE || p->work[1] != 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CopyXAura_Die(p);
  }
}

static void CopyXAura_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
