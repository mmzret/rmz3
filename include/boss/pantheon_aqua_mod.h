#ifndef __INCLUDE_BOSS_PANTHEON_AQUA_MOD_H__
#define __INCLUDE_BOSS_PANTHEON_AQUA_MOD_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct PAquaMod {
  HITBOX_ENTITY_HDR;  // 0x00
  u32 partFlags;      // 0xB4, 部品 (enemy/pantheon_aqua_mod_obj.c) とやり取りするビット
  u8 palAnimID;       // 0xB8, 動かしているパレットアニメの ID (0: なし)
  u8 unk_b9;          // 0xB9
  u16 x;              // 0xBA
  s32 y;              // 0xBC
  Entity* elfx;       // 0xC0
  u8 prevMode;        // 0xC4
  u8 sameModeCount;   // 0xC5, 同じ技を続けて選んだ回数
  u8 unk_c6[30];      // 0xC6
} PAquaMod;
static_assert(sizeof(PAquaMod) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_PANTHEON_AQUA_MOD_H__
