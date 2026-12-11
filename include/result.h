#ifndef __INCLUDE_RESULT_H__
#define __INCLUDE_RESULT_H__

#include "gba/gba.h"
#include "types.h"

struct SquareCursorWidget;

typedef struct ResultState {
  State32 state;                      // 0x00
  s16 frame;                          // 0x04
  s16 subCount;                       // 0x06, frame とは別に段の中で使う 2 つ目のカウンタ, ディスクの一覧のカーソル行や称号を出すまでの待ち時間
  u16 unk_08;                         // 0x08
  u16 unk_0a;                         // 0x0A
  u32 unk_0c;                         // 0x0C
  u32 rank;                           // 0x10
  struct SquareCursorWidget* cursor;  // 0x14
  u8 codenamePrefix;                  // 0x18
  u8 codenameSuffix;                  // 0x19
  u16 unk_1a;                         // 0x1A
  u8 unk_1c[8];                       // 0x1C
  Widget* w;                          // 0x24
  u8 unk_28[216];                     // 0x28
} ResultState;
static_assert(sizeof(ResultState) == 256);

// ------------------------------------------------------------------------------------------------------------------------------------

void ResultScreen_Init(ResultState* p);
bool32 ResultScreen_Update(ResultState* p);

#endif  // __INCLUDE_RESULT_H__
