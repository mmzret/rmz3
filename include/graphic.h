#ifndef __INCLUDE_GRAPHIC_H__
#define __INCLUDE_GRAPHIC_H__

#include "gba/gba.h"

// ROM に置かれたグラフィックとパレットのデータを指す型

typedef struct Graphic {
  u32 src;           // 0x00, SELF_REL_PTR(&src)
  u32 size : 22;     // 0x04.0, unit is byte.
  u32 tileId : 10;   // 0x04.22,dst tile id in VRAM
  u16 rowsize;       // 0x08, map2d が 1のときに、1行あたりのサイズ(バイト単位), 詳しくは LoadGraphic の map2d のところを参照
  u16 map2d : 1;     // 0x0A.0, VRAMにタイルデータを配置する時のレイアウト, タイルアニメーションや選択中のエルフのカテゴリ名など サイズが小さめで表示内容が頻繁に変化するグラフィックデータのために使っているっぽい, 0: linear(1D), 1: non-linear(2D)
  u16 lz77 : 1;      // 0x0A.1, LZ77 compressed?
  u16 no_pal : 1;    // 0x0A.2, Graphic構造体の後ろに、使わないがPalette構造体があることを示すフラグ (ColorGraphic[] として扱いたいときのPadding), プログラム上では使われてなくて、あくまで開発者にわかりやすくするためのものと思われる?
  u16 tilesize : 8;  // 0x0A.3, (g->tilesize << 3) がこのグラフィックを構成するタイル1枚あたりのバイト数 (様々な bpp を想定していた?)
  u16 prop_b11 : 1;  // 0x0A.11, ???
  u16 rlu : 1;       // 0x0A.12, RLU compressed
  u16 prop_b13 : 3;  // 0x0A.13, ???
} Graphic;
static_assert(sizeof(Graphic) == 12);

// パレットの情報を持った構造体(ヘッダみたいなもの)
typedef struct Palette {
  u32 src;     // 0x00, palette data starts from `(void *)&src + src`
  u16 size;    // 0x04, unit is byte
  bool8 lz77;  // 0x06, lz77 compressed?
  u8 dst;      // 0x07, PaletteID (0..15)
} Palette;
static_assert(sizeof(Palette) == 8);

typedef struct {
  Graphic g;    // 0x00
  Palette pal;  // 0x0C
} ColorGraphic;
static_assert(sizeof(ColorGraphic) == 20);

#endif  // __INCLUDE_GRAPHIC_H__
