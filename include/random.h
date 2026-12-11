#ifndef __INCLUDE_RANDOM_H__
#define __INCLUDE_RANDOM_H__

#include "gba/gba.h"

#define LCG(s) ((((s) * 0x343FD + 0x269EC3) << 1) >> 1)

extern u32 gRng;

#define RANDOM(rng) ((rng = LCG(rng)) >> 16)

// 中心から ±spread の範囲の乱数 (-spread 以上 spread 未満) を足すときに使う
// 外側を括弧で囲まない, x + JITTER(...) は x - spread + 乱数 と展開され, x += JITTER(...) とは足す順が変わる (原典もこの違いで命令の並びが分かれている)
#define JITTER(rng, spread) -(spread) + RANDOM(rng) % ((spread) * 2)

// --------------------------------------------

// タイトル画面、 一部のミニゲームの乱数
#define LCG2(s) ((s) * 0x41C64E6D + 12345)
#define RANDOM2(rng) ((rng = LCG2(rng)) >> 16)

#endif  // __INCLUDE_RANDOM_H__
