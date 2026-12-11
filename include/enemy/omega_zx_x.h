#ifndef __INCLUDE_ENEMY_OMEGA_ZX_X_H__
#define __INCLUDE_ENEMY_OMEGA_ZX_X_H__

#include "entity.h"
#include "gba/gba.h"

// OmegaZX のスプライト部分 (というか手前の X っぽい部分)
typedef struct OmegaZX_X {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 c;         // 0xB4
  s32 beamWidth;      // 0xBC, レーザーの太さ, PIXEL(32) まで広がってから細くなる
  u8 unk_c0[4];       // 0xC0
} OmegaZX_X;
static_assert(sizeof(OmegaZX_X) == sizeof(HitboxEntity) + 16);

#endif  // __INCLUDE_ENEMY_OMEGA_ZX_X_H__
