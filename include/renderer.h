#ifndef __INCLUDE_RENDERER_H__
#define __INCLUDE_RENDERER_H__

#include "gba/gba.h"
#include "types.h"

// 描画に順番を設定するための描画タスク管理

// 1 フレーム分の画面の位置, Renderer_Flush が ViewCenter から Viewport_Compute で作って描画のコールバックに渡す
typedef struct Viewport {
  Coords32 center;      // 0x00, 画面の中心の座標 (ViewCenter.pos の写し)
  PixelCoords topLeft;  // 0x08, 画面の左上の座標, ピクセルにそろえた 8.8 の値で揺れのずれも含む, 描画側は (座標 - topLeft) >> 8 で画面上の位置を出す
  Coords32 offset;      // 0x10, 揺れのずれ (ViewCenter.offset の写し)
} Viewport;
static_assert(sizeof(Viewport) == 24);

// 画面の中心をどこにするか, 座標は持たずにほかの座標を指す, Renderer_SetViewCenter で Renderer に結び付ける
typedef struct ViewCenter {
  Coords32* pos;     // 0x00, 画面の中心にする座標, カメラでは &Camera.pos, UI では &gGameState.unk_0dc4
  Coords32* offset;  // 0x04, 中心からの揺れのずれ, カメラでは &Camera.quake, それ以外は (0, 0) を指す
  void* _;           // 0x08, 使われていない
} ViewCenter;
static_assert(sizeof(ViewCenter) == 12);

// 任意の型のポインタ + そのポインタと Viewport で呼び出すコールバック
typedef struct RenderNode {
  struct RenderNode* next;                    // 0x00, 同じ優先度を持つ次のタスクへのポインタ
  void (*fn)(struct RenderNode*, Viewport*);  // 0x04
} RenderNode;
static_assert(sizeof(RenderNode) == 8);

typedef struct {
  RenderNode node;  // 0x00
  void* ptr;        // 0x08, 任意のポインタ
  u8 buf[20];       // 0x0C, 汎用
} RenderData;
static_assert(sizeof(RenderData) == 32);

typedef RenderNode* DrawQueue[4][32];

typedef struct Renderer {
  DrawQueue slow_buffer;   // 0x0, タスク用のメモリ領域(IWRAMに余裕がない場合はここを使う)
  DrawQueue* tasks;        // 0x200, 現在の DrawQueue へのポインタ
  ViewCenter* viewCenter;  // 0x204, &Camera.viewCenter か &gGameState.viewCenterUI
  void* _;                 // 0x208, Unused
} Renderer;
static_assert(sizeof(Renderer) == 524);

void Renderer_Init(Renderer* r);
void Renderer_SetViewCenter(Renderer* r, ViewCenter* viewCenter);
void Renderer_PrependTask(Renderer* r, RenderNode* task);
void Renderer_SendTask(Renderer* r, RenderNode* task, s16 prio, s16 x);
void Renderer_Clear(Renderer* r);
void Renderer_Flush(Renderer* r);

void SetTaskCallback(RenderNode* t, void* cb);

#endif  // __INCLUDE_RENDERER_H__
