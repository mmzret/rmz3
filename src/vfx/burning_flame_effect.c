#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// 旧居住区などの蔦の燃える炎のエフェクト
// メインは solid/burning_flame.c だが、 Solid のスロットに余裕がないときはこの VFX を代わりに生成する

s16 FUN_080cb528(VFX*);
void FUN_080cb4c0(VFX*);

static void VFX29_Init(VFX*);
static void VFX29_Update(VFX*);
static void VFX29_Die(VFX*);

const VFXRoutine gBurningFlameFXRoutine = {
    [ENTITY_INIT] = (void*)VFX29_Init,
    [ENTITY_UPDATE] = (void*)VFX29_Update,
    [ENTITY_DIE] = (void*)VFX29_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};  // 0x0836EBB8

static void VFX29_Init(VFX* p) {
  p->flags |= FLIPABLE;
  FUN_080cb4c0(p);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  VFX29_Update(p);
}

static void VFX29_Update(VFX* p) {
  if (!FUN_080cb528(p)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void VFX29_Die(VFX* _) {}
