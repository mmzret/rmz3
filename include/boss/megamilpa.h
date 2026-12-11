#ifndef __INCLUDE_BOSS_MEGAMILPA_H__
#define __INCLUDE_BOSS_MEGAMILPA_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Megamilpa {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 home;      // 0xB4, 地面の穴の中央, 本体も節もここを中心に動く
  u8 repeatCount;     // 0xBC, prevMode を続けて選んだ回数, 同じ技は続けて 2 回まで
  u8 prevMode;        // 0xBD, 前回 Mode1 で選んだ技
  u8 unk_be[2];       // 0xBE, [0] は 0 なら右の穴から出て左の穴へ潜り 1 なら逆, [1] は半円の攻撃で本体と節の向きを上下左右とも反転する
  s32 nodeSignals;    // 0xC0, 節 (MegamilpaNode) への合図, bit0 で半円を描く攻撃, bit1 で縦に昇り降りする攻撃を始める
  s32 progress;       // 0xC4, 技の進み具合, 半円の攻撃では回った角度 (Q8), それ以外はフレーム数
  bool8 rumbling;     // 0xC8, 地鳴りの音 (SE_UNK_10d) を鳴らしている
  u8 unk_c9[3];       // 0xC9
  u8 buffer[24];      // 0xCC
} Megamilpa;
static_assert(sizeof(Megamilpa) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_MEGAMILPA_H__
