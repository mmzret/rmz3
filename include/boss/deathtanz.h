#ifndef __INCLUDE_BOSS_DEATHTANZ_H__
#define __INCLUDE_BOSS_DEATHTANZ_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Deathtanz {
  HITBOX_ENTITY_HDR;        // 0x00
  Coords32 home;            // 0xB4, .x は部屋の中央, .y は床の高さ (落とした岩もここで止まる)
  u8 jumpLength;            // 0xBC, 跳ぶ距離の段階, 0 なら壁へ跳び, 1〜3 は Mode3 で 32 * n + 16 px 跳ぶ
  bool8 pendingFlip;        // 0xBD, 振り向きアニメを再生したので, 次に待機に入るときに向きを反転する
  bool8 scytheBack;         // 0xBE, 投げた鎌 (DeathtanzProjectile) が戻ってきた
  bool8 guillotineAgain;    // 0xBF, ギロチンドロップの 2 回目 (反対の壁から) を出している
  u8 rockHp;                // 0xC0, 落とした岩 (DeathtanzRock) の残り耐久
  u8 scythes;               // 0xC1, 手に持っている鎌, bit0 と bit1 が 1 本ずつ
  bool8 attackedFromRight;  // 0xC2, 最後に攻撃してきたものが右にいたか
  u8 prevMode;              // 0xC3, 前回 ChooseNextMode で選んだ技
  u8 repeatCount;           // 0xC4, prevMode を続けて選んだ回数, 0 でないと同じ技は選ばない
  u8 unk_c5[3];             // 0xC5
  Coords32 hitFrom;         // 0xC8, 最後に攻撃してきたゼロの位置, リコイルロッドで吹き飛ぶ向きに使う
  u8 unk_d0[20];            // 0xD0
} Deathtanz;
static_assert(sizeof(Deathtanz) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_DEATHTANZ_H__
