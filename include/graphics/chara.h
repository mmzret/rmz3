#ifndef __INCLUDE_GRAPHICS_CHARA_H__
#define __INCLUDE_GRAPHICS_CHARA_H__

#include "graphic.h"

// gCharaGraphicOffsets in "src/data/graphic_table/sprite_chara.s"
#if MODERN
extern const u32 gCharaGraphicOffsets[];
#define CHARA_GRAPHICS ((void*)(gCharaGraphicOffsets))
#else
// gCharaGraphicOffsets の決め打ちの番地 (graphics/object.h の OBJECT_GRAPHICS / OBJECT_PALETTES と同じ持ち方)
// 表の各要素は自分の番地からの相対オフセットで, 先頭からのずれ ofs (= 4 * i + 要素の値) の所に ColorGraphic がある, パレットはその 12 バイト後ろ
#define CHARA_GRAPHICS ((void*)(0x083B8C8C))
#endif

#define CHARA_PALETTES ((void*)((CHARA_GRAPHICS) + sizeof(Graphic)))

#define gCharaGraphic(ofs) ((const Graphic*)((CHARA_GRAPHICS) + (ofs)))
#define gCharaPalette(ofs) ((const Palette*)((CHARA_PALETTES) + (ofs)))

// キャラのグラフィックを置くタイル番号とパレット番号を決める (読み込みはしない), graphics/object.h の SET_OBJECT_VRAM のキャラ版
#define SET_CHARA_VRAM(n, tile, pal)                               \
  {                                                                \
    u32 __id__ = (n);                                              \
    gCharaTilenums[__id__] = (tile), gCharaPalIDs[__id__] = (pal); \
  }

#endif  // __INCLUDE_GRAPHICS_CHARA_H__
