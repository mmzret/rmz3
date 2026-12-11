#ifndef __INCLUDE_GRAPHICS_DIALOG_H__
#define __INCLUDE_GRAPHICS_DIALOG_H__

#include "graphic.h"

// gDialogGraphics in "src/data/graphic_table/dialog.s"
// 会話ウィンドウの絵の表 (src/data/graphic_table/dialog.s), 顔の絵とメッセージウィンドウの枠が ColorGraphic で並ぶ
#if MODERN
extern const ColorGraphic gDialogGraphics[];
#define _gDialogGraphics ((u32)gDialogGraphics)
#else
#define _gDialogGraphics 0x085A7EC4
#endif

#define _gDialogPalettes ((_gDialogGraphics) + sizeof(Graphic))

// base 番目から数えて n 番目の絵とパレット
#define DIALOG_GRAPHIC(base, n) ((void*)(_gDialogGraphics + ((base) * sizeof(ColorGraphic)) + ((n) * sizeof(ColorGraphic))))
#define DIALOG_PALETTE(base, n) ((void*)((_gDialogPalettes + ((base) * sizeof(ColorGraphic))) + ((n) * sizeof(ColorGraphic))))

#endif  // __INCLUDE_GRAPHICS_DIALOG_H__
