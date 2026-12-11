#ifndef __INCLUDE_SPRITE_H__
#define __INCLUDE_SPRITE_H__

#include "gba/gba.h"
#include "renderer.h"
#include "types.h"

typedef struct EntityOamData {
  /*0x00*/ u32 y : 8;
  /*0x01*/ u32 affineMode : 2;  // 0x1, 0x2 = 0x3
  /*    */ u32 objMode : 2;     // 0x4, 0x8 = 0xC
  /*    */ u32 mosaic : 1;      // 0x10
  /*    */ u32 bpp : 1;         // 0x20
  /*    */ u32 shape : 2;       // 0x40, 0x80

  // OBJ Attribute 1 (Affine)
  /*0x02*/ u32 x : 9;
  /*    */ u32 matrixNum : 5;  // bits 3/4 are h-flip/v-flip if not in affine mode
  /*    */ u32 size_affine : 2;

  /*0x04*/ u16 tileNum : 10;
  /*    */ u16 priority : 2;
  /*    */ u16 paletteNum : 4;

  // OBJ Attribute 1 (Non affine)
  /*0x06*/ u8 unused : 4;
  /*    */ u8 xflip : 1;
  /*    */ u8 yflip : 1;
  /*    */ u8 size : 2;
  /*    */ u8 : 8;
} EntityOamData;  // 8 bytes
static_assert(sizeof(EntityOamData) == 8);

// Entityを表す複数のスプライトが集まったメタスプライト(モーションによっては複数のメタスプライトを持つ時もある)
typedef struct Sprite {
  struct Sprite* p;                       // 0x00
  void (*fn)(struct Sprite*, Viewport*);  // 0x04, Renderer_Flush
  Metasprite* sprites;                    // 0x08, メタスプライトの配列 (VFX* が入る時も)
  Coords32* c;                            // 0x0C
  EntityOamData oam;                      // 0x10
  bool8 xflip;                            // 0x18
  bool8 yflip;                            // 0x19
  u8 spriteIdx;                           // 0x1A, .sprites の idx (どのメタスプライトを表示するか)
  u8 angle;                               // 0x1B
  struct {
    u16 x;
    u16 y;
  } mag;  // 0x1C, size magnification (x, y)
} Sprite;
static_assert(sizeof(Sprite) == sizeof(RenderData));

void ViewCenter_Init(ViewCenter* p, Coords32* pos, u32 _, void* nullVal);
void Viewport_Compute(Viewport* p, ViewCenter* center, void* _);

void TaskCB_DrawRegularSprite(Sprite* s, Viewport* vp);
void TaskCB_DrawRotatableSprite(Sprite* s, Viewport* vp);
void TaskCB_DrawScaleRotateSpriteDouble(Sprite* s, Viewport* vp);
void TaskCB_DrawScaleRotateSprite(Sprite* s, Viewport* vp);

void Sprite_InitRegular(Sprite* s, Metasprite* sprites, Coords32* c);
void Sprite_InitRotatable(Sprite* s, Metasprite* sprites, Coords32* c);
void Sprite_InitScaleRotateDouble(Sprite* s, Metasprite* sprites, Coords32* c);
void Sprite_InitScaleRotate(Sprite* s, Metasprite* sprites, Coords32* c);

void Sprite_Rotate(Sprite* s, s32 angle);
void Sprite_ScaleRotate(Sprite* s, s32 angle);

// 引数の型を書かずに Sprite_ScaleRotate を呼ぶための別名, 呼び出し側の一致に必要
#if MODERN
#define Sprite_ScaleRotateNoProto Sprite_ScaleRotate
#else
void Sprite_ScaleRotateNoProto() __attribute__((alias("Sprite_ScaleRotate")));
#endif

#endif  // __INCLUDE_SPRITE_H__
