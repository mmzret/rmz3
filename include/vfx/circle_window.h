#ifndef __INCLUDE_VFX_CIRCLE_WINDOW_H__
#define __INCLUDE_VFX_CIRCLE_WINDOW_H__

#include "entity.h"
#include "gba/gba.h"
#include "vfx.h"

// CircleWindow.work[0], CreateCircleWindow の kind
enum {
  CIRCLE_DEBUG = 0,     // 未使用, 半径 (A/B) と d.y (R/L) をボタンで操作でき, 色は白と薄い緑で点滅する
  CIRCLE_NORMAL = 1,    // 呼び出し側が制御する, HDMA の設定は gIntrManager.nextRasterDma に置く
  CIRCLE_UNUSED_2 = 2,  // 未使用, CIRCLE_NORMAL と同じ
  CIRCLE_TR_DMA = 3,    // CIRCLE_NORMAL と同じだが, HDMA の設定は gIntrManager.rasterTransfers[0] に置く (Actor_UpdateInjuredOmega)
};

// 背景色で塗りつぶした円を WIN1 で描く VFX
typedef struct CircleWindow {
  ENTITY_HDR;          // 0x00
  ENTITY_RENDER_TASK;  // 0x28
  // 0x74.. は共用体, 共用体のメンバとして書くとどの読み書きとも重なりうる扱いになり, radius を書いたあとに呼び出し側が owner などを読み直す (原典と同じ, Actor_UpdateOmegaDefeatFlash など)
  union {
    struct {
      u8 color[3];  // 0x74, 円の色 (RGB, 各 5bit)
      bool8 erase;  // 0x77, 0 以外にすると消える
      s32 radius;   // 0x78, 半径 (Q8 のピクセル)
      u8 winin1;    // 0x7C
      u8 winout;    // 0x7D
      u32 pad_80;   // 0x80
    } circle;
    u16 raw[8];
  } u;
} CircleWindow;
static_assert(sizeof(CircleWindow) == sizeof(VFX));

Entity* CreateCircleWindow(Coords32* c, u8 kind, u8 r2);

#endif  // __INCLUDE_VFX_CIRCLE_WINDOW_H__
