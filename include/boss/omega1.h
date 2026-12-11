#ifndef __INCLUDE_BOSS_OMEGA1_H__
#define __INCLUDE_BOSS_OMEGA1_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Omega1 {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4;          // 0xB4
  s8 prevModes[2];    // 0xB5
  u8 unk_b7;          // 0xB7
  s32 homeY;          // 0xB8, 登場時の高さ, 倒されるとここへ戻る
  Entity* unk_bc;     // 0xBC, CreateOmega1wBodyGlow
  u16 hoverPhase;     // 0xC0, 上下にふわふわ揺れる sin の位相 (Hover)
  u8 unk_c2[6];       // 0xC2
  void* sword;        // 0xC8, CreateOmega1gSword
  u8 unk_cc[8];       // 0xCC
  u32 handSignals;    // 0xD4, 手 (Omega1wHand) への合図, bit0: 戦闘開始, bit1: 手を撃破演出のモードにする, bit3: 撃破演出でスクリプトの合図を受けた
  u8 unk_d8[12];      // 0xD8
} Omega1;
static_assert(sizeof(Omega1) == sizeof(Boss));

Entity* CreateOmega1gHand(Coords32* c, bool8 isLeftHand, Omega1* omega);
Entity* CreateOmega1gSword(Coords32* c, u8 r1, void* omega1);

#endif  // __INCLUDE_BOSS_OMEGA1_H__
