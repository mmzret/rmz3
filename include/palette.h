#ifndef __INCLUDE_PALETTE_H__
#define __INCLUDE_PALETTE_H__

#include "gba/gba.h"
#include "types.h"

struct Palette;

// PaletteManager.filter
#define FILTER_BLACK 0x00
#define FILTER_NONE 0x20
#define FILTER_WHITE 0x40

typedef struct PaletteManager {
  rgb555 buf[512];             // 0x0
  u8 filter[3];                // 0x400, Fadeレベル (0x0: 真っ黒, 0x20: フェードなし, 0x40: 真っ白), [0] = Red, [1] = Green, [2] = Blue
  u16 unk_404;                 // 0x404
  u16 unk_406;                 // 0x406
  void (*post_process)(void);  // 0x408, 最終的なパレットに対して、適用される関数, このゲームでは、サイバー空間 で画面を緑っぽくする用途でのみ使われている
} PaletteManager;
static_assert(sizeof(PaletteManager) == 1036);

extern PaletteManager gPaletteManager;  // 0x03002AC0

void InitPaletteManager(void);
void FlushPalette(void);
void LoadPalette(const struct Palette* p, u32 ofs);

#endif  // __INCLUDE_PALETTE_H__
