#include "global.h"
#include "world.h"

// MAP_LAYER_TERRAIN のチャンクから, ワールド座標にあるタイルの属性を引くための処理 (描画は layer_renderer.c)

/**
 * @param attr 壊れた宇宙船なら gStage0_TileAttrs (各タイルの attr がわかる)
 * @param tiles 壊れた宇宙船なら gSpacecraft_Tiles (各タイル を構成するGBAのタイルがわかる)
 * @param chunks 壊れた宇宙船なら gStage0_Chunks (これで　チャンクID から チャンクを構成する タイル(のID) がわかる)
 * @param map MAP_LAYER_TERRAIN を構成するチャンク (これで チャンク座標　から チャンクID　がわかる)
 * @note 0x08006DB8
 */
void ResetTerrainMapTemplate(TerrainMapTemplate* tmpl, TileAttr* attr, Tile* tiles, Chunk* chunks, const ChunkLayout* map) {
  tmpl->attrs = attr;
  tmpl->tiles = tiles;
  tmpl->chunks = chunks;
  tmpl->map = map;
}

// ステージ全体でのピクセル座標 c にあるタイルの属性を返す
static u8 UNUSED TerrainMap_GetTileAttrAtPixel(TerrainMapTemplate* p, Coords32* c) {
  s32 cx = c->x / 240, cy = c->y / 160;
  u8 chunkID = ((const u8*)(p->map + 1))[cy * p->map->stride + cx];
  return p->attrs[((TileID*)p->chunks)[chunkID * 150 + ((c->x % 240) >> 4) + ((c->y % 160) >> 4) * 15]];
}

// ステージ全体でのタイル座標 (x, y) にあるタイルの属性を返す
static u8 UNUSED TerrainMap_GetTileAttr(TerrainMapTemplate* p, u32 x, u32 y) {
  u32 cx = x / 15, cy = y / 10;
  u8 chunkID = ((const u8*)(p->map + 1))[cy * p->map->stride + cx];
  return p->attrs[((TileID*)p->chunks)[chunkID * 150 + x % 15 + (y % 10) * 15]];
}

static u8 UNUSED TerrainMap_GetChunkTileAttr(TerrainMapTemplate* p, u8 chunkID, s32 tx, s32 ty) {
  // チャンクを 15x10 タイルずつ並んだ 1 本の配列として引く
  return p->attrs[((TileID*)p->chunks)[chunkID * 150 + tx + ty * 15]];
}
