#ifndef __INCLUDE_BOSS_WORMER_H__
#define __INCLUDE_BOSS_WORMER_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Wormer {
  HITBOX_ENTITY_HDR;      // 0x00
  s32 floorY;             // 0xB4
  u16 nerpleTimer;        // 0xB8, 次に PurpleNerple を呼ぶまでのフレーム数 (Or Wormer だけ)
  bool8 swallowedNerple;  // 0xBA, 流砂に落ちた PurpleNerple が沈んで届いた (PurpleNerple_Mode9 が立てる)
  bool8 carriesNerple;    // 0xBB, 地上に出たときの swallowedNerple, 立っていれば岩の代わりに殻を吐く
  Entity* elfx;           // 0xBC
  u8 side;                // 0xC0, Blanc Wormer が中央の右と左のどちらに出るか
  u8 unk_c1[3];           // 0xC1
  s32 centerX;            // 0xC4, 画面の中央の x
  u8 unk_c8[28];          // 0xC8
} Wormer;
static_assert(sizeof(Wormer) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_WORMER_H__
