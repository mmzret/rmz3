#ifndef __INCLUDE_BOSS_PHANTOM_H__
#define __INCLUDE_BOSS_PHANTOM_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct BossPhantom {
  HITBOX_ENTITY_HDR;        // 0x00
  u8 anim;                  // 0xB4, sPhantomMotions の添字
  u8 unk_b5[2];             // 0xB5
  u8 rideJumpTime;          // 0xB7, 手裏剣に飛び乗るまでのフレーム数
  s32 rideJumpStartX;       // 0xB8
  Coords32 rideTarget;      // 0xBC, 飛んでいる手裏剣に飛び乗る位置
  u32 partFlags;            // 0xC4, 分身など (enemy/phantom_sub.c) とやり取りするビット
  u8 shufflesLeft;          // 0xC8, 分身を入れ替えられる残り回数
  u8 shuffleSide;           // 0xC9, 入れ替えのたびに反転し, 中央から左右どちらにずらすかを決める
  u8 unk_ca;                // 0xCA
  bool8 attackedFromRight;  // 0xCB, 攻撃を受けたときに Zero が右にいたか
  u8 unk_cc[4];             // 0xCC
  void* unk_d0;             // 0xD0
  s32 arenaLeft;            // 0xD4
  s32 arenaRight;           // 0xD8
  u32 arenaWidth;           // 0xDC
  s32 arenaCenter;          // 0xE0
} BossPhantom;
static_assert(sizeof(BossPhantom) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_PHANTOM_H__
