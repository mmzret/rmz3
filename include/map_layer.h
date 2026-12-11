#ifndef __INCLUDE_MAP_LAYER_H__
#define __INCLUDE_MAP_LAYER_H__

#include "bg.h"
#include "chunk.h"
#include "layer_renderer.h"
#include "tile.h"

// ステージは最大 3 枚のマップレイヤー (MapLayer) を持ち, 1 枚のマップレイヤーは 1 枚の BG に割り当てられる (MapLayer.bg)
// layer[0] が BG1, layer[1] が BG2, layer[2] が BG3 とは限らない

typedef enum {
  MAP_LAYER_TERRAIN = 0,  // 地形レイヤ (足場や坂道などの当たり判定のある地形を持つメインのマップレイヤー)
  MAP_LAYER_1 = 1,        // 当たり判定を持たない装飾用のレイヤ, 旧居住区のツタやキノコ, 水面など
  MAP_LAYER_2 = 2,        // 当たり判定を持たない装飾用のレイヤ, 雲などの背景が多い, MAP_LAYER_1 と用途を区別しているかは不明
  MAP_LAYER_NUM = 3,
} MapLayerType;  // MapLayer.type

enum LayerRoutine {
  LAYER_UPDATE = 0,  // World_Update で呼び出される
  LAYER_DRAW = 1,    // RenderTask_World で呼び出される
  LAYER_EXIT = 2,    // World_Exit, MapLayer_Update で呼び出される
};

struct MapLayer;
struct MapDef;

typedef void (*MapLayerFunc)(struct MapLayer*, const struct MapDef*);
typedef MapLayerFunc MapLayerRoutine[3];  // LayerRoutine で引く

// マップレイヤー, ステージの BG 1 枚分
typedef struct MapLayer {
  MapLayerRoutine fn;                    // 0x00, LayerRoutine で引く関数 (MapDef からステージごとのものを写す)
  u16 type;                              // 0x0C, マップレイヤーの種類 (MapLayerType)
  u8 phase;                              // 0x0E, ルーチンの進行段階 (0 で初期化する)
  u8 unk_0f;                             // 0x0F
  u16 unk_10;                            // 0x10
  u16 unk_12;                            // 0x12
  LayerRenderer gfx;                     // 0x14
  Coords32 viewportOffset;               // 0x2C, 画面の揺れのずれ (Viewport.offset の写し), 画面が揺れているときに 0 以外になる
  PixelCoords viewportLeftTopPixel;      // 0x34, 今の画面左上のワールド座標 (ピクセル単位)
  PixelCoords prevViewportLeftTopPixel;  // 0x3C, 前のフレームの viewportLeftTopPixel
  Coords32 scrollRate;                   // 0x44, 視差スクロールの倍率, 画面の位置に掛ける (0x100 で等倍, 0x200 で 2 倍)
  PixelCoords scrollOffset;              // 0x4C, 倍率を掛けた位置に足すずらし量 (ピクセル単位), MapDef.scrollOffset から写す
  PixelCoords prevScrollOffset;          // 0x54, 前のフレームの scrollOffset
  u32 bg;                                // 0x5C, このマップレイヤーを割り当てる BG (USE_BGn), bit0-3 が (1 << n), bit4 以降が BG の番号 n
  u32 prio;                              // 0x60, BGCNTn の優先度 (bit0-1)
  u32 screenBase;                        // 0x64, BG マップの配置先 (MapDef.screenBase から写す)
  union {
    u8 raw[32];
    struct {
      u8 wasAbove;    // 0x68, 前回チャンクを差し替えたときにカメラが y 560 より上にいたか (2 はまだ差し替えていない)
      u8 _[3];        // 0x69
      u8 unk_6c[28];  // 0x6C
    } resistanceBase;
    struct {
      u32 cloudTimer;  // 0x68, 空の雲を流す時間, Layer8Update が毎フレーム数える
      u8 unk_6c[28];   // 0x6C
    } resistanceBaseSky;
    struct {
      u32 frameCounter;  // 0x68, 例: 壊れた宇宙船で背景の雲の流れと連動
      u8 unk_6c[28];     // 0x6C
    } spacecraft;
    struct {
      s32 eruptionX[3];  // 0x68
      u8 unk_74[20];     // 0x74
    } volcano;
    struct {
      u8 frameCounter;  // 0x68
      u8 _[3];          // 0x69
      u8 unk_6c[28];    // 0x6C
    } ocean;
    struct {
      s32 scrollTimer;  // 0x68
      Coords32 c;       // 0x6C
      u8 unk_74[20];    // 0x74
    } missile;
    struct {
      Coords32 speed;  // 0x68
      Coords32 pos;    // 0x70
      u8 unk_78[16];   // 0x78
    } missileLayer5;
    struct {
      Solid* electricWater;  // 0x68, 水位が上がったときに水面に流す電気の当たり判定 (ElectricField)
      u8 unk_6c[28];         // 0x6C
    } sunkenLib;
    struct {
      Solid* electricWalls[4];  // 0x68, エレクトリックケージの間に左右の壁と天井と床に流す電気の当たり判定 (ElectricField)
      u8 unk_78[16];            // 0x78
    } sunkenLibLayer5;
    struct {
      Solid* electricWalls[4];  // 0x68, エレクトリックケージの間に左右の壁と天井と床に流す電気の当たり判定 (ElectricField)
      u8 unk_78[16];            // 0x78
    } weilLaboLayer10;
    struct {
      bool8 omegaShown;  // 0x68, BG にオメガ第1形態の絵を描いたときの OMEGA_SHOWN
      bool8 win1On;      // 0x69, オメガの絵に使うウィンドウ 1 を有効にしたか
      u8 unk_6a[30];     // 0x6A
    } weilLaboLayer8;
    struct {
      Solid* steels[6];  // 0x68, 出した鉄骨の足場 (StructuralSteel), レイヤ 5 は 6 個, レイヤ 6 は 4 個使う
      u8 unk_80[8];      // 0x80
    } eFacility;
  } work;  // 0x68, ステージによる
} MapLayer;
static_assert(sizeof(MapLayer) == 136);

void MapLayer_DrawGeneral(MapLayer* p, const struct MapDef* _);

#endif  // __INCLUDE_MAP_LAYER_H__
