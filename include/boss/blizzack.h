#ifndef __INCLUDE_BOSS_BLIZZACK_H__
#define __INCLUDE_BOSS_BLIZZACK_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

// link は頭に重ねる氷の角 (BlizzackSub)
typedef struct Blizzack {
  HITBOX_ENTITY_HDR;        // 0x00
  s32 leftWallX;            // 0xB4
  s32 ceilingY;             // 0xB8
  s32 floorY;               // 0xBC
  s32 lastX;                // 0xC0, 前のフレームの x, 壁に近づきすぎたらここに戻す
  bool8 attackedFromRight;  // 0xC4, 最後に攻撃してきたゼロが右にいた
  bool8 zeroFrozen;         // 0xC5, ゼロが床の氷柱に凍らされている
  u8 iceSpikeCount;         // 0xC6, 床に立っている氷柱の数
  u8 unk_c7;                // 0xC7
  s16 se;                   // 0xC8, 鳴らしているブリザードの音
  u8 unk_ca[2];             // 0xCA
  s8 lastModes[3];          // 0xCC, 最近選んだ技, [0] が最新, 同じ技は続けて 2 回まで
  u8 unk_cf;                // 0xCF
  s8 maxHp;                 // 0xD0
  u8 unk_d1[3];             // 0xD1
  Entity* elfx;             // 0xD4, Element Effect
  s32 rightWallX;           // 0xD8
  s32 centerX;              // 0xDC, 部屋の中央の x
  s8 hornTimer;             // 0xE0, 炎を受けて氷の角が溶けてから生え戻るまでの残り, 0 なら角がある
  u8 unk_e1[3];             // 0xE1
} Blizzack;
static_assert(sizeof(Blizzack) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_BLIZZACK_H__
