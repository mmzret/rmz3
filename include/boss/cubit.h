#ifndef __INCLUDE_BOSS_CUBIT_H__
#define __INCLUDE_BOSS_CUBIT_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Cubit {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4;          // 0xB4
  s8 prevModes[2];    // 0xB5
  u8 unk_b7;          // 0xB7
  s32 arenaTop;       // 0xB8, 部屋の上端 (床から 124px 上)
  s32 arenaLeft;      // 0xBC, 部屋の左の壁
  Entity* elfx;       // 0xC0, Element FX
  u8 unk_c4[4];       // 0xC4
  bool8 floating;     // 0xC8, 宙に浮いている (待機中は上下に揺れる)
  u8 unk_c9;          // 0xC9
  u8 column;          // 0xCA, いる列 (columnX の添字, 0: 左, 1: 中央, 2: 右)
  u8 unk_cb;          // 0xCB
  Entity* flame;      // 0xCC, 技で出した炎, 消えるまで見張る
  u8 unk_d0[4];       // 0xD0
  s32 columnX[3];     // 0xD4, 部屋を横に 3 等分したそれぞれの中央の X
  s32 columnWidth;    // 0xE0, 部屋を横に 3 等分した幅
} Cubit;
static_assert(sizeof(Cubit) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_CUBIT_H__
