#ifndef __INCLUDE_TRIG_H__
#define __INCLUDE_TRIG_H__

#include "gba/types.h"

// これを直書きせずに SIN / COS を使うこと
extern const s16 gSineTable[256];

// 角度は 1 周 256 段階で, 0 が右, 64 が下 (画面の +y)
// 値は Q8 (256 倍) なので, 長さ r を掛けるときは Q8_MUL(COS(a), r) のように Q8_MUL か Q8_MUL_FLOOR で割り戻す
#define SIN(index) (gSineTable[(u8)(index)])
#define COS(index) (gSineTable[(u8)((index) + 64)])

#endif  // __INCLUDE_TRIG_H__
