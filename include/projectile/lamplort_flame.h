#ifndef __INCLUDE_PROJECTILE_LAMPLORT_FLAME_H__
#define __INCLUDE_PROJECTILE_LAMPLORT_FLAME_H__

#include "entity.h"
#include "gba/gba.h"

typedef struct LamplortFlame {
  HITBOX_ENTITY_HDR;  // 0x00
  u32 signals;        // 0xB4, Lamplort からの合図, bit0 で火を吹き始め, bit1 で止める
  u8 unk_b8[12];      // 0xB8
} LamplortFlame;      // 132 bytes
static_assert(sizeof(LamplortFlame) == sizeof(HitboxEntity) + 16);

#endif  // __INCLUDE_PROJECTILE_LAMPLORT_FLAME_H__
