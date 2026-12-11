#include "entity_pool.h"
#include "global.h"
#include "tile.h"
#include "vfx.h"

// コピーXの氷の弾 (通常のアイスショットとそのチャージ版) が残す粒

static void CopyXIcePtcl_Init(VFX*);
static void CopyXIcePtcl_Update(VFX*);
static void CopyXIcePtcl_Die(VFX*);

const VFXRoutine gCopyXIcePtclRoutine = {
    [ENTITY_INIT] = (VFXFunc)CopyXIcePtcl_Init,
    [ENTITY_UPDATE] = (VFXFunc)CopyXIcePtcl_Update,
    [ENTITY_DIE] = (VFXFunc)CopyXIcePtcl_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreateCopyXIcePtcl(Entity* e, u8 fall) {
  if (gVFXHeaderPtr->remaining > 23) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_COPYX_ICE_PTCL);
      p->work[0] = fall;
      p->work[1] = 0;
      p->owner = (void*)e;
      *(&p->pos) = *(&e->pos);
    }
  }
}

static void CopyXIcePtcl_Init(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 4));
  p->work[2] = 32;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  CopyXIcePtcl_Update(p);
}

static void CopyXIcePtcl_Update(VFX* p) {
  UpdateSpriteAnimation(p);
  p->work[2]--;
  if ((p->work[2] & 3) >= 2) {  // 2フレームごとに点滅
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (p->work[0] != 0) {
    p->pos.y += PIXEL(1);
    if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
      SET_VFX_ROUTINE(p, ENTITY_DIE);
      return;
    }
  }
  if (p->work[2] == 0) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

static void CopyXIcePtcl_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
