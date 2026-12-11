#ifndef __INCLUDE_INPUT_H__
#define __INCLUDE_INPUT_H__

#include "gba/gba.h"
#include "input_bits.h"
#include "types.h"

// 1 台分のキー入力の状態, Input_Update が毎フレーム更新する
typedef struct InputState {
  InputBits held;       // 0x00, 今押されているキー
  InputBits prevHeld;   // 0x02, 1 フレーム前の held
  InputBits pressed;    // 0x04, このフレームで押し始めたキー
  InputBits repeat;     // 0x06, 押し始めと, 押し続けたときのキーリピートで立つキー
  bool16 connected;     // 0x08, キーを読んだ枠だけ 1 になる (gInput[0] だけ), 読む所は無い
  s8 repeatTimers[10];  // 0x0A, キーごとの次のリピートまでのフレーム数 (添字はキーのビット番号)
  u8 repeatDelay;       // 0x14, 押し始めから最初のリピートまでのフレーム数
  u8 repeatInterval;    // 0x15, 2 回目以降のリピートの間隔のフレーム数
} InputState;
static_assert(sizeof(InputState) == 24);

// [0] が実際のキー入力
// [1] は 不使用 & 用途不明, キーを読まないので held はいつも 0 で vm.c が gStageRun.input2 に写すが, その値を使う所は無い
extern InputState gInput[2];

void Input_Init(void);
void Input_Update(void);

#endif  // __INCLUDE_INPUT_H__
