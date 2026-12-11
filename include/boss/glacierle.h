#ifndef __INCLUDE_BOSS_GLACIERLE_H__
#define __INCLUDE_BOSS_GLACIERLE_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

// Glacierle.stateFlags
#define GLACIERLE_ARMS_ON_BODY (1 << 0)  // 腕を伸ばしておらず体に付いている, 腕を伸ばす技で 0 にし, 伸ばした腕 (GlacierleAtkArm) を消すと 1 に戻す
#define GLACIERLE_QUAKE (1 << 1)         // カクタスプレスの着地かハンマーパンチが壁に当たって部屋を揺らした, つらら (GlacierleIcicle) が落ちはじめる

// 腕を伸ばしている間は owner が吸盤, link が手 (どちらも GlacierleAtkArm)
typedef struct Glacierle {
  HITBOX_ENTITY_HDR;        // 0x00
  u32 stateFlags;           // 0xB4, GLACIERLE_ARMS_ON_BODY など
  Entity* elfx;             // 0xB8, Element Effect
  s32 centerX;              // 0xBC, 部屋の中央の x
  u8 prevMode;              // 0xC0, 前回 ChooseNextMode で選んだ技
  u8 repeatCount;           // 0xC1, prevMode を続けて選んだ回数, 0 でないと同じ技は選ばない
  bool8 attackedFromRight;  // 0xC2, 最後に攻撃してきたものが右にいたか
  u8 unk_c3;                // 0xC3
  s32 quakeX;               // 0xC4, 部屋を揺らした x (着地点か殴った壁), つららはここから遠いほど遅れて落ちる
  Coords32 hitFrom;         // 0xC8, 最後に攻撃してきたゼロの位置, リコイルロッドで吹き飛ぶ向きに使う
  u8 unk_d0[20];            // 0xD0
} Glacierle;
static_assert(sizeof(Glacierle) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_GLACIERLE_H__
