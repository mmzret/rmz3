#ifndef __INCLUDE_TILE_H__
#define __INCLUDE_TILE_H__

#include "types.h"

// Tile is a 16x16px block made of 4 GBA tiles (8x8 x 4)

typedef u16 TileID;    // Tile を識別するためのID
typedef u16 TileAttr;  // Tileの属性 (include/constants/tile.h 参照)

typedef BgMapEntry Tile[4];  // 16x16px, BG マップのエントリ 4 つ

typedef struct {
  s16 x;       // 0x0, タイル単位
  s16 y;       // 0x2, タイル単位
  s16 width;   // 0x4, 動かすタイルの横の数(x)
  s16 height;  // 0x6, 動かすタイルの縦の数(y), width * height = 動かすタイルの総数
} TileShift;
static_assert(sizeof(TileShift) == 8);

// --------------------------------------------

// e.g. 0833ccf0
typedef struct TilePatch {
  u16 w;  // 0x0, パッチの横のタイル数
  u16 h;  // 0x2, パッチの縦のタイル数
  // この後に
  // TileID patchs[w*h];
} TilePatch;
static_assert(sizeof(TilePatch) == 4);

// ------------------------------------------------------------------------------------------------------------------------------------

TileAttr GetTileAttr(s32 x, s32 y);
TileAttr Collision_GetAttrAt(s32 x, s32 y);
TileAttr Collision_GetAttrAtTilesOnly(s32 x, s32 y);

void ShiftTiles(s32 x16, s32 y16, const TileShift* s);
void PatchTileMap(s32 x, s32 y, const u16* patch);

#endif  // __INCLUDE_TILE_H__
