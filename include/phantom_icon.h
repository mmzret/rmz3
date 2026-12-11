#ifndef __INCLUDE_PHANTOM_ICON_H__
#define __INCLUDE_PHANTOM_ICON_H__

#include "gba/gba.h"
#include "renderer.h"

// ファントムのミニゲームの残機の顔アイコン, PhantomMinigameState.icons に置かれる描画タスク
typedef struct PhantomIconSprite {
  RenderNode node;  // 0x00
  Coords32* coord;  // 0x08, 表示する座標 (PhantomMinigameState.iconCoords のどれか)
  struct {
    /*0x0C*/ u32 y : 8;
    /*0x0D*/ u32 affineMode : 2;  // 0x1, 0x2 = 0x3
    /*    */ u32 objMode : 2;     // 0x4, 0x8 = 0xC
    /*    */ u32 mosaic : 1;      // 0x10
    /*    */ u32 bpp : 1;         // 0x20
    /*    */ u32 shape : 2;       // 0x40, 0x80
    /*0x0E*/ u32 x : 9;
    /*    */ u32 matrixNum : 5;  // bits 3/4 are h-flip/v-flip if not in affine mode
    /*    */ u32 size : 2;
    /*0x10*/ u16 tileNum : 10;
    /*    */ u16 priority : 2;
    /*    */ u16 paletteNum : 4;
    u8 pad[2];    // 0x12
  } oam;          // 0x0C
  u8 unk_14[12];  // 0x14
} PhantomIconSprite;
static_assert(sizeof(PhantomIconSprite) == sizeof(RenderData));

void CreatePhantomIcon(PhantomIconSprite* s, Coords32* coord, u8 r2, u16 tilenum);

#endif  // __INCLUDE_PHANTOM_ICON_H__
