#ifndef __INCLUDE_WORLD_H__
#define __INCLUDE_WORLD_H__

#include "boss.h"
#include "chunk.h"
#include "gfx.h"
#include "global.h"
#include "map_def.h"
#include "map_layer.h"
#include "solid.h"
#include "stage/anatre_forest.h"
#include "stage/area_x2.h"
#include "stage/energy_facility.h"
#include "stage/giant_elevator.h"
#include "stage/ice_base.h"
#include "stage/missile_factory.h"
#include "stage/ocean.h"
#include "stage/old_residential.h"
#include "stage/repair_factory.h"
#include "stage/resistance_base.h"
#include "stage/spacecraft.h"
#include "stage/sub_arcadia.h"
#include "stage/sunken_library.h"
#include "stage/twilight_desert.h"
#include "stage/volcano.h"
#include "stage/weil_labo.h"
#include "tile.h"
#include "world_collision.h"

// (StageID << 8) | TilesetIdx, (TilesetIdx は 0..15)
// SELF_REL_PTR(&gStageTilesetOffsets[StageID]) で、 ColorGraphic の配列の先頭アドレス (e.g. gSnowTilesetGraphics) が得られ、TilesetIdx をその配列のインデックス として、タイルセットのグラフィックとパレットのアドレスが得られる
typedef u16 tileset_t;

// n 番目の Collider (gWorld.map.colliders[n]) そのもの, ポインタではないので . で触る
#define COLLIDER(n) (gWorld.map.colliders[n])

typedef struct {
  s32 left;    // 0x00, e.g. レジスタンスベースの4階左
  s32 top;     // 0x04,
  s32 right;   // 0x08, e.g. レジスタンスベースの1階の港
  s32 bottom;  // 0x0C
} Area32;
static_assert(sizeof(Area32) == 16);

// MAP_LAYER_TERRAIN のマップデータのテンプレート (このレイヤは、ミッションなどの進行状況で変化することがあるが、これは静的なデータ)
typedef struct TerrainMapTemplate {
  TileAttr* attrs;         // 0x00
  Tile* tiles;             // 0x04
  Chunk* chunks;           // 0x08, StageTileData.chunks
  const ChunkLayout* map;  // 0x0C, ステージレイヤ0(MAP_LAYER_TERRAIN)の ChunkLayout
} TerrainMapTemplate;
static_assert(sizeof(TerrainMapTemplate) == 16);

// 物理判定を持つEntity (グランドキャノンや旧居住区の燃やせる木, アイスボンの氷など)
typedef struct Collider {
  u16 id;               // 0x00
  TileAttr attr;        // 0x02
  u16 hw;               // 0x04, 横幅の1/2 (Half-Width)
  u16 hh;               // 0x06, 高さの1/2 (Half-Height)
  Coords32 center;      // 0x08, 中心の座標
  Coords32 prevCenter;  // 0x10, 前のフレームの center, 乗っているものを一緒に動かすのに使う
} Collider;             // 24 bytes
static_assert(sizeof(Collider) == 24);

// 地形レイヤ (MAP_LAYER_TERRAIN) のステージ全体のタイルマップ (gWorld.map.tilemap)
//   [0]:          ステージの横幅 (タイル単位), [1] は使われていない
//   [2..89101]:   タイル ID, ステージ全体を 1 枚の 2 次元配列として並べたもの, タイル (x, y) は [2 + 横幅 * y + x] (MAP_OFFSET)
//   [89102..]:    CpuFastSet で全体を塗りつぶすため, 大きさを 32 バイトの倍数にする詰め物と思われる
// タイルとチャンクの座標の関係は chunk.h
typedef u16 TileMap[2 + 89100 + 2];

// チャンク (chunkX, chunkY) の左上のタイルの位置 (タイルマップの [2] からの添字), chunkW はステージの横幅 (チャンク単位)
//   例: 横 10 チャンク (150 タイル) のステージで, チャンク (4, 1) の左上は 150 * 10 * 1 + 15 * 4 = 1560 (CHUNK_OFFSET(10, 4, 1))
#define CHUNK_OFFSET(chunkW, chunkX, chunkY) ((((chunkW) * 15) * (chunkY) * 10) + ((chunkX) * 15))

#define TILEMAP_OFFSET(tileW, tileX, tileY) (((tileW) * (tileY)) + (tileX))  // タイル (tileX, tileY) の位置 (タイルマップの [2] からの添字), tileW はステージの横幅 (タイル単位)

typedef struct MapState {
  TerrainMapTemplate hdr;      // 0x00000, 現在のステージの地形ROMデータ
  Coords32 cameraPos;          // 0x00010, 現在写っているの画面中央の座標
  u16 id;                      // 0x00018, ステージID (Bit7(0x80)は、 初期化関数 (MapDef.fn[0], e.g. ResistanceBase_Init) が実行されていないことを示す)
  u8 colliderLen;              // 0x0001A
  u8 colliderLenPrev;          // 0x0001B
  Collider colliders[32];      // 0x0001C
  Collider collidersPrev[32];  // 0x0031C
  tileset_t tilesets[2];       // 0x0061C, see tileset_t's comment
  u16 enabledBg;               // 0x00620, DISPCNTの bit8..11 つまり BGn有効フラグ
  u16 savedBgCnt[3];           // 0x00622, これはインデックスとBG番号が対応している = savedBgCnt[0]: BG1CNT, savedBgCnt[1]: BG2CNT, savedBgCnt[2]: BG3CNT
  TileMap tilemap;             // 0x00628, .layer[MAP_LAYER_TERRAIN]のステージ全体のTileのマップ, 壁との押し出し判定などで参照される (他のステージレイヤは描画用で参照しないので MAP_LAYER_TERRAIN だけでいい)
  bool16 tilemap_duty;         // 0x2BE48, tilemap がロード時以降書きかわった際にTRUEになるフラグ?
  bool16 reload_graphic;       // 0x2BE4A, メニュー画面などに入って、ワールドで使っていたタイルデータやBGマップが破壊されたときに、ワールドから戻った後、それらを再ロードさせるためのフラグ
  s32 conveyor[2];             // 0x2BE4C, conveyor[0]: TATTR_CONVEYOR0 のタイルに乗っているときのX移動量, conveyor[1]: TATTR_CONVEYOR1 のタイルに乗っているときのX移動量
} MapState;
static_assert(sizeof(MapState) == 179796);

// gWorld, ステージの動的な地形情報
typedef struct World {
  RenderData r;                   // 0x00000
  MapLayer layer[MAP_LAYER_NUM];  // 0x00020
  MapState map;                   // 0x001B8, 現在のステージの地形データ
  s32 sea;                        // 0x2C00C, 海面のY座標
  s32 unused_2c010;               // 0x2C010, 不使用
  Area32 range;                   // 0x2C014, ワールドの動ける範囲
  u16 bgmap[2048];                // 0x2C024, .tilemap をカメラ座標 に応じて (GBAのBGマップ形式に変換して)切り出したもの
  u8 state[4];                    // 0x2D024, 汎用データ領域 (用途はステージごとに変わるが、数値として扱うのは共通っぽく、 entity.mode みたいな感じかも？)
  union {
    u8 raw[264];
    u8 rows[66][4];     // 4 バイト行として見る, ANATRE_SWITCH_PRESSED 参照
    Solid* solids[66];  // 4 バイトの Solid* の並びとして見る
    s32 words[66];      // 4 バイトの s32 の並びとして見る
    SpacecraftState spacecraft;
    VolcanoState volcano;
    OceanState ocean;
    RepairFactoryState repairFactory;
    OldResidentialState oldResidential;
    MissileFactoryState missile;
    TwilightDesertState desert;
    AnatreForestState anatreForest;
    IceBaseState iceBase;
    AreaX2State areaX2;
    EnergyFacilityState eFacility;
    SunkenLibraryState sunkenLib;
    GiantElevatorState giantElevator;
    SubArcadiaState subArcadia;
    WeilLaboState weilLabo;
    ResistanceBaseState rBase;
  } work;  // 0x2D028, ステージごとに用途が変わる
} World;   // 184624 bytes
static_assert(sizeof(World) == 184624);

#define MAP_OFFSET(map, tileX, tileY) (((map)[0] * (tileY)) + (tileX) + 2)
#define GET_TILE(map, tileX, tileY) ((map)->tilemap[MAP_OFFSET((map)->tilemap, (tileX), (tileY))])
#define MAP_ATTR(map, tileX, tileY) (((map)->hdr).attrs[(map)->tilemap[MAP_OFFSET((map)->tilemap, (tileX), (tileY))]])

extern World gWorld;

#define TILESET_ID(n) (gWorld.map.tilesets[(n)] >> 8)
#define TILESET_IDX(n) ((gWorld.map.tilesets[(n)] & 0xFF))

extern const u8 gChunkX[3072];
extern const u8 gChunkY[2048];
extern const StageTileData gStageTileDatas[STAGE_COUNT];

void World_Reset(s32 stageID, Coords32* c);
void World_Update(Coords32* c);
void World_Draw(Renderer* r);
void World_SaveDispRegister(void);
void World_RestoreBackground(void);
void World_Exit(void);
bool8 IsOutOfStage(s32 x, s32 y);
void LoadChunk(s32 chunkX, s32 chunkY, u16 chunkID);

void Collider_Add(u16 id, u16 attr, const Coords32* c, const Rect* size);

/**
 * @brief 添字 i の次の Collider から順に調べ, 座標 (x, y) を含む最初の Collider の添字を返す
 * @param i 調べ始める直前の添字 (先頭から調べるときは -1)
 * @param x Coord X
 * @param y Coord Y
 * @return 見つかった Collider の gWorld.map.colliders での添字, 見つからなければ -1
 */
s32 Collider_FindIndexAt(s32 i, s32 x, s32 y);

#endif  // __INCLUDE_WORLD_H__
