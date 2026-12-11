#ifndef __INCLUDE_CHUNK_H__
#define __INCLUDE_CHUNK_H__

#include "tile.h"

// ステージの座標は次の段階で区切られる
//   coord (1/256 px) -> px -> タイル (16x16 px, TILE_POS(coord)) -> チャンク (15x10 タイル = 240x160 px = 画面 1 枚)
// ステージは ChunkLayout (Chunk Map) にチャンク ID を並べて作られる
// 座標 (x, y) のチャンクは, チャンクの列 gChunkX[TILE_POS(x)] と段 gChunkY[TILE_POS(y)] で Chunk Map を引いて求める
//   例: (500px, 300px) はタイル (31, 18) で, チャンクは左から 3 列目 (gChunkX[31] = 2), 上から 2 段目 (gChunkY[18] = 1)

// Chunk: 15x10 tiles = 240x160 px = GBA display
// Tile(のID)を 15x10ブロック集めて画面全体のグラフィックを表すようにしたもの
typedef TileID Chunk[15 * 10];

// ステージ全体のチャンクマップ
typedef struct ChunkLayout {
  u8 stride;       // 0x0, チャンクマップの配列の1行あたりのチャンク数 (width 以上)
  u8 nullChunkID;  // 0x1, チャンクマップ上のチャンクIDがこの値のときは、そのチャンクは存在しないものとして扱う
  u8 width;        // 0x2, ステージの横幅が画面何枚分か (実際のステージ幅)
  u8 height;       // 0x3, ステージの縦幅が画面何枚分か
  // ここからチャンクマップデータ
  // u8 data[height][stride];
} ChunkLayout;

#endif  // __INCLUDE_CHUNK_H__
