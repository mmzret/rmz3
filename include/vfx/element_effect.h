#ifndef __INCLUDE_VFX_ELEMENT_EFFECT_H__
#define __INCLUDE_VFX_ELEMENT_EFFECT_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

typedef struct ElementEffect {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  Coords32 c;     // 0x74, 親からの位置, y の下位 8 ビットは寿命 (Create で入れる)
  u8 unk_7c[8];   // 0x7C
} ElementEffect;  // 132 bytes
static_assert(sizeof(ElementEffect) == sizeof(VFX));

#endif  // __INCLUDE_VFX_ELEMENT_EFFECT_H__
