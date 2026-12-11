#ifndef __INCLUDE_STAGE_ANATRE_FOREST_H__
#define __INCLUDE_STAGE_ANATRE_FOREST_H__

#include "gba/gba.h"
#include "tile.h"
#include "types.h"

// 0x0202F228
typedef struct AnatreForestState {
  Solid* leaf;                // 0x000
  bool8 redrawTerrain;        // 0x004, 地形のタイルを書き換えると立ち, 地形の BG を全部描き直すと下りる
  Solid* blockBreaker;        // 0x008, リコイルロッドでブロックを壊す判定 (BlockBreaker), AnatreForest_Layer5Update が作る
  u8 activePanims;            // 0x00C, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 sphereTimer;             // 0x00D, おめめのアニメのタイマー, tilesets[0] が 2 番の間だけ進み 0..189 を回る
  u16 unk_00e;                // 0x00E
  bool8 switchPressed[3][4];  // 0x010, AnatreCube のスイッチ (kind1) ごとに押されているか, [n >> 2][n & 3] で引く
  s32 gateOffsets[10];        // 0x01C, スイッチで動く壁ごとの開いた量, 0..PIXEL(64)
  Solid* cubes[4];            // 0x044, 押せるキューブ (kind0)
  Solid* switches[10];        // 0x054, キューブで押すスイッチ (kind1)
  u8 unk_07c[140];            // 0x07C
} AnatreForestState;
static_assert(sizeof(AnatreForestState) == 264);

// AnatreCube のスイッチ n 番が押されているか (switchPressed[n >> 2][n & 3] と同じ場所)
// 保留: ROM と一致するのは gWorld.work を 4 バイト行の配列として [(n >> 2) + 4][n & 3] で引く形だけ, switchPressed で書くと 0x10 の足し方が変わって一致しない
// ステージ側 (AnatreForest_Layer6Update) も行 4, 7, 0x11, 0x15 から同じ数え方で引いているので, 原典での work の表し方は後で考える
#define ANATRE_SWITCH_PRESSED(n) (gWorld.work.rows[((n) >> 2) + 4][(n) & 3])

// --------------------------------------------

struct StageRun;

s16 AnatreForest_MissionUpdate(struct StageRun* p);
s16 AnatreForest_FreeUpdate(struct StageRun* p);
TileAttr AnatreForest_GetTileAt(s32 x, s32 y);
void AnatreForest_ClearTile(s32 x, s32 y);
bool16 AnatreForest_IsBreakableBlock(s32 x, s32 y);
void AnatreForest_BreakBlock(s32 x, s32 y);

#endif  // __INCLUDE_STAGE_ANATRE_FOREST_H__
