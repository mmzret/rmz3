#ifndef __INCLUDE_ENEMY_CLAVEKER_H__
#define __INCLUDE_ENEMY_CLAVEKER_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 initX;          // 0xB4
  u8 xflip;           // 0xB8, 向き (X_FLIP を立てるか)
  u8 unk_b9;          // 0xB9
  u8 unk_ba;          // 0xBA
  u8 hitSide;         // 0xBB, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左
  Entity* elfx;       // 0xBC
  u8 unk_c0[4];       // 0xC0
} Claveker;
static_assert(sizeof(Claveker) == sizeof(Enemy));

#endif  // __INCLUDE_ENEMY_CLAVEKER_H__
