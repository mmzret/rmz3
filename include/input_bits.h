#ifndef __INCLUDE_INPUT_BITS_H__
#define __INCLUDE_INPUT_BITS_H__

#include "gba/types.h"

// 押されているキーのビットが 1 (REG_KEYINPUT とは逆), 下位 10 ビットの並びは REG_KEYINPUT と同じ (A_BUTTON などは gba/io_reg.h)
typedef u16 InputBits;

// 使われていない上位ビットに, イベントのスクリプトが立てる印, イベント中は実際のキー入力の代わりに vm->forcedKey がゲームに渡されるので, そこにこれらを立てる
#define KEY_EVENT (1 << 15)  // イベントがゼロを動かしている

// KEY_EVENT と一緒に立てて, ゼロに強制する行動 (Zero_HandleInput がキーの割り当てを通さずに PAD_* にする)
#define KEY_EVENT_WEAPON (1 << 12)  // 武器のボタン
#define KEY_EVENT_JUMP (1 << 13)    // ジャンプ
#define KEY_EVENT_DASH (1 << 14)    // ダッシュ

#endif  // __INCLUDE_INPUT_BITS_H__
