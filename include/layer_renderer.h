#ifndef __INCLUDE_LAYER_RENDERER_H__
#define __INCLUDE_LAYER_RENDERER_H__

#include "bg.h"
#include "chunk.h"
#include "tile.h"

// MapLayer のうち、BGマップへの描画に必要な情報
typedef struct LayerRenderer {
  PixelCoords drawnTopLeft;   // 0x00, 最後に描いたときの画面左上のワールド座標 (ピクセル単位), 新しい座標と比べて描き直す範囲を決める (毎回すべて描き直すのは重いので)
  u16 bgofs[2];               // 0x08, BGHOFS と BGVOFS に入れる値 (0..511), 常に drawnTopLeft の下位 9 ビット (& 0x1FF)
  Tile* tiledata;             // 0x0C, タイルID -> GBAタイルマップx4
  Chunk* chunks;              // 0x10, chunks[チャンクID] -> 15x10のタイルIDの配列
  const ChunkLayout* layout;  // 0x14, このマップレイヤーのチャンクマップ (ステージ全体分)
} LayerRenderer;
static_assert(sizeof(LayerRenderer) == 24);

void LayerRenderer_UpdateBgOfs(LayerRenderer* l, BgOfs* bgofs);

void LayerRenderer_ScrollChunks(LayerRenderer* l, PixelCoords* lefttop, BgMapEntry* dst);
void LayerRenderer_RedrawChunks(LayerRenderer* l, PixelCoords* lefttop, BgMapEntry* dst);

void LayerRenderer_ScrollTilemap(LayerRenderer* l, PixelCoords* lefttop, u32* dst, TileID* tilemap);
void LayerRenderer_RedrawTilemap16x11(LayerRenderer* l, PixelCoords* lefttop, u32* dst, TileID* tilemap);
void LayerRenderer_RedrawTilemap18x12(LayerRenderer* l, PixelCoords* lefttop, u32* dst, TileID* tilemap);

void LayerRenderer_Reset(LayerRenderer* l, PixelCoords* lefttop, void* dst, Tile* tiledata, Chunk* chunks, const ChunkLayout* map);

#endif  // __INCLUDE_LAYER_RENDERER_H__
