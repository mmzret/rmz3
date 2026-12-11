#ifndef __INCLUDE_ENEMY_OMEGA1G_SWORD_H__
#define __INCLUDE_ENEMY_OMEGA1G_SWORD_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Omega1gSword {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 unk_b4;    // 0xB4
  u8 unk_bc[4];       // 0xBC
  bool8 isVertical;   // 0xC0, 縦向きでゼロの上から突き刺している間 TRUE
  u8 unk_c1[3];       // 0xC1
} Omega1gSword;
static_assert(sizeof(Omega1gSword) == sizeof(Enemy));

#endif  // __INCLUDE_ENEMY_OMEGA1G_SWORD_H__
