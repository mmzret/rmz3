#ifndef __INCLUDE_GFX_H__
#define __INCLUDE_GFX_H__

#include "constants/constants.h"
#include "gba/gba.h"
#include "graphic.h"
#include "tileset_anims.h"

// gObjectGraphics からの Graphic に対応するタイル番号とパレットIDで初期化され、各オブジェクトの描画に使用される (動的に、タイル番号 と パレットID を変更可能)
extern u16 gObjectTilenums[256];  // 0x0202F790
extern u16 gObjectPalIDs[256];    // 0x0202F590

extern const Graphic gGraphic_MiscMenu;  // 0x08547438
extern const Palette gPalette_MiscMenu;  // 0x08547444

void LoadGraphic(const Graphic* g, void* dst_vram_offset);
s32 RequestGraphicTransfer(const void* g, void* dst_vram_offset);
s32 RequestBgMapTransfer(u16* src, void* dst_vram_offset, s32 bytesize);
s32 RequestVRAMFill(u32 fillval, void* dst_vram_offset, s32 bytesize);

void EnableBG0(BgMapEntry* buffer, u32 dst, u32 bytesize, u16 backdrop);
void DisableBG0(void);

#endif  // __INCLUDE_GFX_H__
