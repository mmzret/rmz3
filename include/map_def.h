#ifndef __INCLUDE_MAP_DEF_H__
#define __INCLUDE_MAP_DEF_H__

#include "chunk.h"
#include "map_layer.h"

typedef u8 tileset_ofs_t;  // ((TilesetIdx_0 << 4) | TilesetIdx_1), TilesetIdx_n = gWorld.tilesets[n] の TilesetIdx

// ROM が保持している, ステージのマップの静的な定義

enum ChunkScrollType {
  SCROLL_FREE = 0,          // 0: 自由移動範囲
  SCROLL_STICKY = 2,        // 2..13: 数値の隣の値が2以上異なる場合、部屋の境界を越えない限りスクロールしない (「粘着型」スクロール方式)
  SCROLL_PREVENT_TOP = 14,  // 14: カメラが部屋の上部にスクロールするのを防ぐが、プレイヤーの移動や死亡は阻止しない
  SCROLL_LOCK = 15,         // 15: その部屋にカメラをスクロールさせず、プレイヤーが入室してもプレイヤーを死亡させない
};

// MapDef.behavior の 1 要素, (スクロールの種類 << 12) | (MAP_LAYER_TERRAIN の bgFns の番号 << 8) | (MAP_LAYER_1 の bgFns の番号 << 4) | MAP_LAYER_2 の bgFns の番号
#define LAYER_CB(scroll_type, layer0, layer1, layer2) (((scroll_type) << 12) | (((layer0) << 8) | ((layer1) << 4) | ((layer2) << 0)))

typedef void (*MapFunc)(Coords32*);

// e.g. 0x0863C638
typedef struct {
  s32 tiles;   // 0x00, Tileの配列, タイルID から GBAのタイルID を取得するのに必要,  &self + .tiles
  s32 attrs;   // 0x04, TileAttr の配列, タイルID から そのタイルの属性 を取得するのに必要, &self + .attrs (&.attrs + .attrs ではない)
  s32 chunks;  // 0x08, チャンクの配列, チャンクID から タイルID を取得するのに必要, &self + .chunks
} StageTileData;
static_assert(sizeof(StageTileData) == 12);

// ROMが保持しているステージの静的な情報
typedef struct MapDef {
  u32 id;                                   // 0x00, ステージID
  const MapFunc* fn;                        // 0x04, ステージ自体に割り当てられたルーチン
  const StageTileData* tileData;            // 0x08, 常に &gStageTileDatas[STAGE_ID]
  const ChunkLayout* maps[MAP_LAYER_NUM];   // 0x0C, ステージ全体でチャンクをどう配置するかのデータ (ステージレイヤ3枚分)
  u32 bg[MAP_LAYER_NUM];                    // 0x18, ステージレイヤを割り当てる BG (USE_BGn), bit0-3 が (1 << n), bit4 以降が BG の番号 n
  u32 prio[MAP_LAYER_NUM];                  // 0x24, 各ステージレイヤの BGCNT の優先度
  u32 screenBase[MAP_LAYER_NUM];            // 0x30, 各ステージレイヤのBGマップデータの配置先アドレス
  Coords32 scrollRate[MAP_LAYER_NUM];       // 0x3C, 視差スクロールの倍率, 画面の位置に掛ける (0x100 で等倍)
  PixelCoords scrollOffset[MAP_LAYER_NUM];  // 0x54, レイヤに常に加算されるスクロール値(ピクセル単位) つまりxに16を加えるとレイヤが16pxずれる(あくまでずれるのはレイヤの見た目で地形はずれない)
  const tileset_ofs_t* tilesetOffset;       // 0x6C, チャンク座標 と 読み込むタイルセット の対応表, bit0-3: gWorld.map.tilesets[1], bit4-7: gWorld.map.tilesets[0]
  const MapLayerRoutine* bgFns;             // 0x70, ステージレイヤに割り当てられるルーチンのテーブル, 全部のステージレイヤのルーチンがまとまっており、 ステージレイヤの種類,現在のチャンク から どのルーチンを割り当てるかが決まる
  const u16* behavior;                      // 0x74, チャンクごとのスクロールの種類と各ステージレイヤの bgFns の番号の表 (LAYER_CB)
  s32 conveyor[2];                          // 0x78, TATTR_CONVEYOR0 / TATTR_CONVEYOR1 のタイルに乗っているときの X 移動量
} MapDef;
static_assert(sizeof(MapDef) == 128);

extern const MapDef gStage0MapDef;
extern const MapDef gSpacecraftMapDef;
extern const MapDef gVolcanoMapDef;
extern const MapDef gOceanMapDef;
extern const MapDef gRepairFactoryMapDef;
extern const MapDef gOldResidentialMapDef;
extern const MapDef gResistanceBaseMapDef;
extern const MapDef gMissileFactoryMapDef;
extern const MapDef gTwilightDesertMapDef;
extern const MapDef gAnatreForestMapDef;
extern const MapDef gIceBaseMapDef;
extern const MapDef gAreaX2MapDef;
extern const MapDef gEnergyFacilityMapDef;
extern const MapDef gSnowyPlainsMapDef;
extern const MapDef gSunkenLibraryMapDef;
extern const MapDef gGiantElevatorMapDef;
extern const MapDef gSubArcadiaMapDef;
extern const MapDef gWeilLaboMapDef;

#endif  // __INCLUDE_MAP_DEF_H__
