#ifndef __INCLUDE_GRAPHICS_TILESET_H__
#define __INCLUDE_GRAPHICS_TILESET_H__

#include "gfx.h"
#include "graphic.h"
#include "palette.h"

// gStageTilesetOffsets in "src/data/tilesets.s"
// 各要素は自分の番地からの相対オフセットで, SELF_REL_PTR(&gStageTilesetOffsets[StageID]) がそのステージの ColorGraphic の配列を指す
#if MODERN
extern const u32 gStageTilesetOffsets[];  // 0x087044B0
#define _gStageTilesetOffsets ((u32)gStageTilesetOffsets)
#else
#define _gStageTilesetOffsets 0x087044B0
#endif

#define _gTilesetGraphics(bank) SELF_REL_PTR(_gStageTilesetOffsets + ((bank) * 4))
#define _gTilesetPalettes(bank) (SELF_REL_PTR(_gStageTilesetOffsets + ((bank) * 4)) + 12)

#define TILESET_GRAPHIC(bank, n) (_gTilesetGraphics(bank) + ((n) * sizeof(ColorGraphic)))
#define TILESET_PALETTE(bank, n) (_gTilesetPalettes(bank) + ((n) * sizeof(ColorGraphic)))

// gTilesetAnims, タイルのアニメーションの絵 (gTilesetAnims) は表の 18 番目が指す ColorGraphic の配列
#define gTilesetAnimsOffset ((u32*)((_gStageTilesetOffsets) + (18 * sizeof(u32))))
#define _gTilesetAnims ((const ColorGraphic*)SELF_REL_PTR(gTilesetAnimsOffset))  // 0x087D5A2C

// animID: ANIM_xxx (tileset_anims.h)
// idx: どのアニメーションフレームかを指定する
// 結果として、gTilesetAnims[animID+idx] がロードされる
#define LOAD_ANIM_TILES(animID, idx)                                                  \
  {                                                                                   \
    RequestGraphicTransfer(&(_gTilesetAnims[(animID) + (idx)].g), BG_CHAR_OFFSET(1)); \
    LoadPalette(&(_gTilesetAnims[(animID) + (idx)].pal), 0);                          \
  }

#endif  // __INCLUDE_GRAPHICS_TILESET_H__
