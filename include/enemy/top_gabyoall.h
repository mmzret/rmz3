#ifndef __INCLUDE_ENEMY_TOP_GABYOALL_H__
#define __INCLUDE_ENEMY_TOP_GABYOALL_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct TopGabyoall {
  HITBOX_ENTITY_HDR;  // 0x00
  // props (16bytes, offset: 0xB4..)
  Coords32 home;    // 0xB4, 置かれた位置 (壁や床に付けたあと)
  Entity* elfx;     // 0xBC, Element Effect
  u8 unk_c0[2];     // 0xC0
  bool8 shouldDie;  // 0xC2, 立てると次のフレームで倒れる (ロコモIFが倒れたとき)
  u8 unk_c3;        // 0xC3
} TopGabyoall;
static_assert(sizeof(TopGabyoall) == sizeof(Enemy));

TopGabyoall* CreateTopGabyoall(Coords32* c, u8 r1, u8 r2);

#endif  // __INCLUDE_ENEMY_TOP_GABYOALL_H__
