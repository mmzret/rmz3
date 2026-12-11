#ifndef __INCLUDE_GRAPHICS_BG_H__
#define __INCLUDE_GRAPHICS_BG_H__

#include "bg.h"
#include "gba/gba.h"
#include "gfx.h"
#include "graphic.h"

extern char gBgGraphics[];

// gBgMapOffsets in "src/data/bg/tilemap.s"
#if MODERN
#define _gBgMapOffsets ((u32)gBgMapOffsets)
#else
#define _gBgMapOffsets 0x085222A0
#endif

// gBgGraphics in "src/data/bg/graphics.s"
#if MODERN
#define _gBgGraphics ((u32)gBgGraphics)
#else
#define _gBgGraphics 0x08547280
#endif

#define _gBgPalettes ((_gBgGraphics) + sizeof(Graphic))

#define BGMAP(n) (SELF_REL_PTR((u32*)(_gBgMapOffsets + ((n) * 4))) + sizeof(BgMapHeader))
#define BG_GRAPHIC(n) ((void*)((const ColorGraphic*)_gBgGraphics + (n)))
#define BG_PALETTE(n) ((void*)((const ColorGraphic*)_gBgPalettes + (n)))

#endif  // __INCLUDE_GRAPHICS_BG_H__
