#ifndef __INCLUDE_GRAPHICS_ELF_MUGSHOT_H__
#define __INCLUDE_GRAPHICS_ELF_MUGSHOT_H__

#include "graphic.h"

// gElfMugshotGraphics in "src/data/graphic_table/cyberelf.s"
// エルフの顔の絵の表 (gElfMugshotGraphics) の決め打ちの番地, パレットはその 12 バイト後ろ
#if MODERN
extern const ColorGraphic gElfMugshotGraphics[];
#define _gElfMugshotGraphics ((u32)gElfMugshotGraphics)
#else
#define _gElfMugshotGraphics 0x08635F24
#endif

#define _gElfMugshotPalettes ((_gElfMugshotGraphics) + sizeof(Graphic))

// n 番目の絵とパレット
#define ELF_MUGSHOT_GRAPHIC(n) ((const Graphic*)(_gElfMugshotGraphics + (n) * sizeof(ColorGraphic)))
#define ELF_MUGSHOT_PALETTE(n) ((const Palette*)(_gElfMugshotPalettes + (n) * sizeof(ColorGraphic)))

#endif  // __INCLUDE_GRAPHICS_ELF_MUGSHOT_H__
