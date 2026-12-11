#ifndef __INCLUDE_GRAPHICS_OBJECT_H__
#define __INCLUDE_GRAPHICS_OBJECT_H__

#include "gfx.h"
#include "graphic.h"
#include "palette.h"

// gObjectGraphics in "src/data/graphic_table/sprite_object.s"
#if MODERN
extern const ColorGraphic gObjectGraphics[];  // 0x085D78F8
#define OBJECT_GRAPHICS ((void*)(gObjectGraphics))
#else
#define OBJECT_GRAPHICS ((void*)(0x085D78F8))
#endif

#define OBJECT_PALETTES ((void*)((OBJECT_GRAPHICS) + sizeof(Graphic)))

#define gObjectGraphic(ofs) ((const Graphic*)(OBJECT_GRAPHICS + (ofs)))
#define gObjectPalette(ofs) ((const Palette*)(OBJECT_PALETTES + (ofs)))

// Object の絵 (OMxxx) を gObjectTilenums / gObjectPalIDs の位置へすぐに読み込む
// 番号はいったん __id__ に受ける, この形でないと LocomoIF_Init などが一致しない
#define LOAD_OBJECT_GRAPHIC(n)                                                       \
  {                                                                                  \
    u32 __id__ = (n);                                                                \
    u32 __ofs__ = (sizeof(ColorGraphic) * __id__);                                   \
    {                                                                                \
      const Graphic* g = gObjectGraphic(__ofs__);                                    \
      LoadGraphic(g, (void*)((gObjectTilenums[__id__] - g->tileId) * 32 + 0x10000)); \
    }                                                                                \
    {                                                                                \
      const Palette* pal = gObjectPalette(__ofs__);                                  \
      LoadPalette(pal, (gObjectPalIDs[__id__] - pal->dst) * 32 + PLTT_SIZE / 2);     \
    }                                                                                \
  }

// LOAD_OBJECT_GRAPHIC と同じだが, 絵の転送は RequestGraphicTransfer で予約する
#define REQUEST_OBJECT_GRAPHIC(n)                                                               \
  {                                                                                             \
    u32 __id__ = (n);                                                                           \
    u32 __ofs__ = (sizeof(ColorGraphic) * __id__);                                              \
    {                                                                                           \
      const Graphic* g = gObjectGraphic(__ofs__);                                               \
      RequestGraphicTransfer(g, (void*)((gObjectTilenums[__id__] - g->tileId) * 32 + 0x10000)); \
    }                                                                                           \
    {                                                                                           \
      const Palette* pal = gObjectPalette(__ofs__);                                             \
      LoadPalette(pal, (gObjectPalIDs[__id__] - pal->dst) * 32 + PLTT_SIZE / 2);                \
    }                                                                                           \
  }

// オブジェクトのグラフィックを置くタイル番号とパレット番号を決める (読み込みはしない), 前の番号を戻すのに使う
// 番号を 1 度だけ __id__ に受ける形は LOAD_OBJECT_GRAPHIC_EX と同じで, 番号の配列のアドレスを値より先に作る
#define SET_OBJECT_VRAM(n, tile, pal)                                \
  {                                                                  \
    u32 __id__ = (n);                                                \
    gObjectTilenums[__id__] = (tile), gObjectPalIDs[__id__] = (pal); \
  }

// LOAD_OBJECT_GRAPHIC と同じだが, 先に読み込み先のタイル番号とパレット番号を決める
// 番号を 1 度だけ __id__ に受けて代入と読み込みの両方に使う, この形だと同じ関数の中で番号を定数に畳む所とレジスタに持つ所が原典どおりに分かれる
#define LOAD_OBJECT_GRAPHIC_EX(n, tile, pal)                                           \
  {                                                                                    \
    u32 __id__ = (n);                                                                  \
    gObjectTilenums[__id__] = (tile), gObjectPalIDs[__id__] = (pal);                   \
    {                                                                                  \
      u32 ofs = (sizeof(ColorGraphic) * __id__);                                       \
      {                                                                                \
        const Graphic* g = gObjectGraphic(ofs);                                        \
        LoadGraphic(g, (void*)((gObjectTilenums[__id__] - g->tileId) * 32 + 0x10000)); \
      }                                                                                \
      {                                                                                \
        const Palette* pal_ = gObjectPalette(ofs);                                     \
        LoadPalette(pal_, (gObjectPalIDs[__id__] - pal_->dst) * 32 + PLTT_SIZE / 2);   \
      }                                                                                \
    }                                                                                  \
  }

#endif  // __INCLUDE_GRAPHICS_OBJECT_H__
