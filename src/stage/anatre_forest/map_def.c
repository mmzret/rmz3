#include "bg.h"
#include "global.h"
#include "graphics/tileset.h"
#include "layer_renderer.h"
#include "palette_animation.h"
#include "quake.h"
#include "solid.h"
#include "stage/anatre_forest.h"
#include "stagerun.h"
#include "window.h"
#include "world.h"

#define STAGE (gWorld.work.anatreForest)

// STAGE.cubes[i], STAGE.switches[i] と同じ場所, work を Solid* の並びとして [i + 17] で引かないと一致しない (ANATRE_SWITCH_PRESSED と同じ癖)
#define CUBE(i) (gWorld.work.solids[(i) + 17])
#define SWITCH(i) (gWorld.work.solids[(i) + 21])
#define GATE_OFFSET(i) (gWorld.work.words[(i) + 7])  // STAGE.gateOffsets[i] と同じ場所

// AnatreForestState.activePanims, 動かしているパレットアニメの組
enum AnatreForestPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_218..220
  PANIMS_TILESET1_1 = 1 << 1,  // tilesets[1] が 1 番のとき, PANIM_221
  PANIMS_TILESET0_2 = 1 << 2,  // tilesets[0] が 2 番のとき, PANIM_222..226
  PANIMS_TILESET1_3 = 1 << 3,  // tilesets[1] が 3 番のとき, PANIM_227..228
};

Solid* CreateBlockBreaker(u8);
void CreateFallingBlock(u8, s32, s32);
Solid* CreateAnatreCubeKind0(Coords32*);
Solid* CreateAnatreCubeKind1(u8, Coords32*);

static void AnatreForest_Init(Coords32*);
static void AnatreForest_Update(Coords32*);
static void AnatreForest_Draw(Coords32*);
static void AnatreForest_Exit(Coords32*);

static const MapFunc sAnatreForestMapRoutine[4] = {
    AnatreForest_Init,
    AnatreForest_Update,
    AnatreForest_Draw,
    AnatreForest_Exit,
};

static void AnatreForest_Init(Coords32* _) {
  STAGE.leaf = NULL;
  STAGE.redrawTerrain = FALSE;
  STAGE.blockBreaker = NULL;
  STAGE.activePanims = 0;
  STAGE.sphereTimer = 0;
}

static void AnatreForest_Update(Coords32* _) {
  if (STAGE.leaf == NULL) {
    STAGE.leaf = CreateLeafBurn(1);
  }

  if ((gWorld.map.tilesets[0] >> 8 == ST_ANATRE_FOREST) && ((gWorld.map.tilesets[0] & 0xFF) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_218, 0);
      StartPaletteAnimation(PANIM_219, 0);
      StartPaletteAnimation(PANIM_220, 0);
    }
    StepPaletteAnimation(PANIM_218);
    StepPaletteAnimation(PANIM_219);
    StepPaletteAnimation(PANIM_220);

  } else if ((STAGE.activePanims & PANIMS_TILESET0_0)) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_218);
    RemovePaletteAnimation(PANIM_219);
    RemovePaletteAnimation(PANIM_220);
  }

  if ((gWorld.map.tilesets[1] >> 8 == ST_ANATRE_FOREST) && ((gWorld.map.tilesets[1] & 0xFF) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_221, 0);
    }
    StepPaletteAnimation(PANIM_221);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_1)) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_221);
  }

  if ((gWorld.map.tilesets[0] >> 8 == ST_ANATRE_FOREST) && ((gWorld.map.tilesets[0] & 0xFF) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_2;
      StartPaletteAnimation(PANIM_222, 0);
      StartPaletteAnimation(PANIM_223, 0);
      StartPaletteAnimation(PANIM_224, 0);
      StartPaletteAnimation(PANIM_225, 0);
      StartPaletteAnimation(PANIM_226, 0);
    }
    StepPaletteAnimation(PANIM_222);
    StepPaletteAnimation(PANIM_223);
    StepPaletteAnimation(PANIM_224);
    StepPaletteAnimation(PANIM_225);
    StepPaletteAnimation(PANIM_226);
    STAGE.sphereTimer++;
    if (STAGE.sphereTimer == 190) {
      STAGE.sphereTimer = 0;
    }

  } else if ((STAGE.activePanims & PANIMS_TILESET0_2)) {
    STAGE.activePanims ^= PANIMS_TILESET0_2;
    RemovePaletteAnimation(PANIM_222);
    RemovePaletteAnimation(PANIM_223);
    RemovePaletteAnimation(PANIM_224);
    RemovePaletteAnimation(PANIM_225);
    RemovePaletteAnimation(PANIM_226);
  }

  if ((gWorld.map.tilesets[1] >> 8 == ST_ANATRE_FOREST) && ((gWorld.map.tilesets[1] & 0xFF) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_3;
      StartPaletteAnimation(PANIM_227, 0);
      StartPaletteAnimation(PANIM_228, 0);
    }
    StepPaletteAnimation(PANIM_227);
    StepPaletteAnimation(PANIM_228);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_3)) {
    STAGE.activePanims ^= PANIMS_TILESET1_3;
    RemovePaletteAnimation(PANIM_227);
    RemovePaletteAnimation(PANIM_228);
  }
}

// FAKEMATCH(const-table-reread)
static u8 sSphereFrames[6][2] __attribute__((section(".rodata")));

// 0x08010444
// tilesets[0] が 2 番の間, おめめのタイルを sphereTimer に応じたコマに差し替える
static void AnatreForest_Draw(Coords32* _) {
  if ((TILESET_ID(0) == ST_ANATRE_FOREST) && (TILESET_IDX(0) == 2)) {
    u16 i;
    for (i = 0; STAGE.sphereTimer > sSphereFrames[i][0]; i++) {
    }
    LOAD_ANIM_TILES(ANIM_ANATRE_SPHERE, sSphereFrames[i][1]);
  }
}

static void AnatreForest_Exit(Coords32* _) {
  Solid* leaf;
  if (leaf = STAGE.leaf, leaf != NULL) {
    leaf->flags &= ~DISPLAY;
    leaf->flags &= ~FLIPABLE;
    EXIT_BODY(leaf);
    SET_SOLID_ROUTINE(leaf, ENTITY_DISAPPEAR);
  }
  RemovePaletteAnimation(PANIM_218);
  RemovePaletteAnimation(PANIM_219);
  RemovePaletteAnimation(PANIM_220);
  RemovePaletteAnimation(PANIM_221);
  RemovePaletteAnimation(PANIM_222);
  RemovePaletteAnimation(PANIM_223);
  RemovePaletteAnimation(PANIM_224);
  RemovePaletteAnimation(PANIM_225);
  RemovePaletteAnimation(PANIM_226);
  RemovePaletteAnimation(PANIM_227);
  RemovePaletteAnimation(PANIM_228);
}

static void AnatreForest_Layer2Update(MapLayer*, const MapDef*);
static void AnatreForest_Layer3Update(MapLayer*, const MapDef*);
static void AnatreForest_Layer4Update(MapLayer*, const MapDef*);
static void AnatreForest_Layer4Draw(MapLayer*, const MapDef*);
static void AnatreForest_Layer5Update(MapLayer*, const MapDef*);
static void AnatreForest_Layer5Exit(MapLayer*, const MapDef*);
static void AnatreForest_Layer6Update(MapLayer*, const MapDef*);
static void AnatreForest_Layer6Exit(MapLayer*, const MapDef*);

static const MapLayerRoutine sAnatreForestLayerRoutine[7] = {
    [0] =
        {
             [LAYER_UPDATE] = NULL,
             [LAYER_DRAW] = NULL,
             [LAYER_EXIT] = NULL,
             },
    [1] =
        {
             [LAYER_UPDATE] = NULL,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [2] =
        {
             [LAYER_UPDATE] = AnatreForest_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = AnatreForest_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = AnatreForest_Layer4Update,
             [LAYER_DRAW] = AnatreForest_Layer4Draw,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = AnatreForest_Layer5Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = AnatreForest_Layer5Exit,
             },
    [6] =
        {
             [LAYER_UPDATE] = AnatreForest_Layer6Update,
             [LAYER_DRAW] = NULL,
             [LAYER_EXIT] = AnatreForest_Layer6Exit,
             },
};

static void AnatreForest_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0xC0;
    (l->scrollRate).y = 0xC0;
    (l->scrollOffset).x = 0x74C;
    (l->scrollOffset).y = 0x58;
    l->phase++;
  }
}

static void AnatreForest_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollOffset).x = 0xE98;
    (l->scrollOffset).y = 0xA0;
    l->phase++;
  }
}

static void AnatreForest_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
    l->phase++;
  }
}

static void AnatreForest_Layer4Draw(MapLayer* l, const MapDef* _) {
  s32 x, y;
  u32 dx, dy;
  PixelCoords lefttop;
  LayerRenderer* g;

  g = &l->gfx;

  x = (l->viewportLeftTopPixel).x;
  y = (l->viewportLeftTopPixel).y;

  dx = (u32)(x - (l->prevViewportLeftTopPixel).x) + 15;
  dy = (u32)(y - (l->prevViewportLeftTopPixel).y) + 15;

  y += DISPLAY_HEIGHT * 3;

  lefttop.x = ((l->viewportOffset).x >> 8) + x;
  lefttop.y = ((l->viewportOffset).y >> 8) + y;

  if ((dx >= 31) || (dy >= 31) || STAGE.redrawTerrain) {
    LayerRenderer_RedrawTilemap18x12(g, &lefttop, SCREEN_ADDR(l->bg >> 4), gWorld.map.tilemap);
  } else {
    LayerRenderer_ScrollTilemap(g, &lefttop, SCREEN_ADDR(l->bg >> 4), gWorld.map.tilemap);
  }

  STAGE.redrawTerrain = FALSE;
  LayerRenderer_UpdateBgOfs(g, &gVideoRegBuffer.bgofs[l->bg >> 4]);
}

static void AnatreForest_Layer5Update(MapLayer* l, const MapDef* _) {
  if (STAGE.blockBreaker == NULL) {
    STAGE.blockBreaker = CreateBlockBreaker(0);
  }
}

static void AnatreForest_Layer5Exit(MapLayer* l, const MapDef* _) {
  Solid* p = STAGE.blockBreaker;
  if (p != NULL) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    STAGE.blockBreaker = NULL;
  }
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// [sphereTimer のしきい値, ANIM_ANATRE_SPHERE からのコマ], sphereTimer がしきい値以下になる最初の行のコマを出す
// FAKEMATCH(const-table-reread)
static u8 sSphereFrames[6][2] __attribute__((section(".rodata"))) = {
    {160, 0},
    {176, 1},
    {180, 2},
    {184, 0},
    {251, 1},
    {255, 2},
};  // 0x08340128

// 動く壁ごとの閉じているときの範囲 [左上, 右下]
static const Coords32 sGateAreas[10][2] = {
    [0] = {{PIXEL(2912), PIXEL(480)}, {PIXEL(3008), PIXEL(592)}},
    [1] = {{PIXEL(3264), PIXEL(480)}, {PIXEL(3360), PIXEL(608)}},
    [2] = {{PIXEL(3600), PIXEL(512)}, {PIXEL(3696), PIXEL(640)}},
    [3] = {{PIXEL(3936), PIXEL(448)}, {PIXEL(4032), PIXEL(576)}},
    [4] = {{PIXEL(4272), PIXEL(480)}, {PIXEL(4368), PIXEL(576)}},
    [5] = {{PIXEL(4672), PIXEL(464)}, {PIXEL(4768), PIXEL(560)}},
    [6] = {{PIXEL(5072), PIXEL(496)}, {PIXEL(5168), PIXEL(592)}},
    [7] = {{PIXEL(5584), PIXEL(496)}, {PIXEL(5680), PIXEL(592)}},
    [8] = {{PIXEL(5936), PIXEL(304)}, {PIXEL(6032), PIXEL(400)}},
    [9] = {{PIXEL(6336), PIXEL(176)}, {PIXEL(6432), PIXEL(272)}},
};  // 0x08340134

// 動く壁ごとの [sGateHitboxes の添字と BG の横のずらし量 (128 ピクセル単位), 開く向き (0: 上, 1: 下, 2: 左, 3: 右)]
static const u8 sGateParams[10][2] = {
    {0, 0},
    {1, 0},
    {1, 1},
    {1, 0},
    {2, 3},
    {2, 3},
    {2, 1},
    {2, 2},
    {2, 3},
    {2, 1}
};  // 0x083401D4

// 動く壁の当たり判定の大きさ
static const Rect sGateHitboxes[3] = {
    {PIXEL(48), PIXEL(56), PIXEL(96), PIXEL(112)},
    {PIXEL(48), PIXEL(64), PIXEL(96), PIXEL(128)},
    {PIXEL(48), PIXEL(48), PIXEL(96), PIXEL(96) },
};

// 押せるキューブ (kind0) を出す座標
static const Coords32 sCubeCoords[4] = {
    {PIXEL(3152), PIXEL(560)},
    {PIXEL(3472), PIXEL(592)},
    {PIXEL(4160), PIXEL(608)},
    {PIXEL(5968), PIXEL(576)},
};

// キューブで押すスイッチ (kind1) を出す座標
static const Coords32 sSwitchCoords[10] = {
    {PIXEL(2872), PIXEL(560)},
    {PIXEL(3192), PIXEL(592)},
    {PIXEL(3544), PIXEL(608)},
    {PIXEL(3880), PIXEL(592)},
    {PIXEL(4256), PIXEL(600)},
    {PIXEL(4568), PIXEL(592)},
    {PIXEL(4952), PIXEL(592)},
    {PIXEL(5464), PIXEL(576)},
    {PIXEL(5928), PIXEL(448)},
    {PIXEL(6312), PIXEL(464)},
};

typedef struct TilePatch1x1 {
  TilePatch size;
  TileID data[1 * 1];
} TilePatch1x1;

static const TilePatch1x1 sClearTilePatch = {
    .size = {1, 1},
    .data = {0},
};

typedef struct TilePatch3x3 {
  TilePatch size;
  TileID data[3 * 3];
} TilePatch3x3;

static const TilePatch3x3 sBreakBlockPatch = {
    .size = {3, 3},
    .data = {0, 0, 0, 0, 0, 0, 0, 0, 0},
};

// スイッチで開け閉めするゲートを BG の窓で描き, 開閉の動きと音, ゲートの当たり判定, キューブとスイッチの生成を受け持つ
// RESIDUAL
// 残差: ゲートの開閉のループの増分で, 原典はループの頭の i << 16 を callee-saved のレジスタに写して使い回す (GCSE の PRE で消えた形), こちらは作り直すので i が呼び出しをまたいで生き, l が r7 でなく r9 に, moving が sb でなく sl に入り, 全体のレジスタがずれる (522 対 521 命令)
// 試済: Tier A, B (MemFill32, if の並び, 表を [10][2] で引く, else if の形), C (宣言の並び, このループだけ別の変数), sGateAreas / sGateParams の const を外す (変わらないので const-table-reread ではない)
// 未: PRE がこちらの増分の i << 16 を消さない理由 (GCSE の式 42 は表に載っている)
NON_MATCH static void AnatreForest_Layer6Update(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  const u16 n = l->bg;
  bool32 moving = FALSE;
  s32 vx, vy;
  s16 i;
  Coords32 area[2];

  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
    MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
    Bg_LoadMap(n, gBgMapOffsets, BG_ANATRE_FOREST_106, 0, 0);
    Bg_LoadMap(n, gBgMapOffsets, BG_ANATRE_FOREST_107, 16, 0);
    Bg_LoadMapTo(SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, gBgMapOffsets, BG_ANATRE_FOREST_108, 0, 0);
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[1] = 0xFF;
    gWindowRegBuffer.winin[2] |= 6;
    gWindowRegBuffer.winin[2] &= ~8;
    for (i = 0; i < 10; i++) {
      ANATRE_SWITCH_PRESSED(i) = FALSE;
      GATE_OFFSET(i) = 0;
      SWITCH(i) = NULL;
    }
    for (i = 0; i < 4; i++) {
      CUBE(i) = NULL;
    }
    l->phase++;
  }

  vx = ((l->viewportLeftTopPixel).x << 8) + (l->viewportOffset).x;
  vy = ((l->viewportLeftTopPixel).y << 8) + (l->viewportOffset).y;

  for (i = 0; i < 10; i++) {
    if (ANATRE_SWITCH_PRESSED(i)) {
      if (GATE_OFFSET(i) < PIXEL(64)) {
        AppendQuake(1, &CAM->pos);
        GATE_OFFSET(i) += 0x80;
        moving = TRUE;
        if (GATE_OFFSET(i) >= PIXEL(64)) {
          GATE_OFFSET(i) = PIXEL(64);
          AppendQuake(3, &CAM->pos);
          PlaySound(SE_UNK_e2);
        }
      }
    } else {
      if (GATE_OFFSET(i) != 0) {
        AppendQuake(1, &CAM->pos);
        GATE_OFFSET(i) -= 0x40;
        moving = TRUE;
        if (GATE_OFFSET(i) == 0) {
          AppendQuake(3, &CAM->pos);
          PlaySound(SE_UNK_e2);
        }
      }
    }
  }

  if (moving) {
    if (!isSoundPlaying(SE_UNK_10d)) {
      PlaySound(SE_UNK_10d);
    }
    SetStageNoiseVolume(SE_UNK_10d);
  } else {
    if (isSoundPlaying(SE_UNK_10d)) {
      StopSound(SE_UNK_10d);
    }
  }

  for (i = 0; i < 10; i++) {
    area[0].x = sGateAreas[i][0].x;
    area[0].y = sGateAreas[i][0].y;
    area[1].x = sGateAreas[i][1].x;
    area[1].y = sGateAreas[i][1].y;
    if (sGateParams[i][1] == 0) {
      area[0].y -= GATE_OFFSET(i);
      area[1].y -= GATE_OFFSET(i);
    } else if (sGateParams[i][1] == 1) {
      area[0].y += GATE_OFFSET(i);
      area[1].y += GATE_OFFSET(i);
    } else if (sGateParams[i][1] == 2) {
      area[0].x -= GATE_OFFSET(i);
      area[1].x -= GATE_OFFSET(i);
    } else if (sGateParams[i][1] == 3) {
      area[0].x += GATE_OFFSET(i);
      area[1].x += GATE_OFFSET(i);
    }
    if ((area[0].x < vx + PIXEL(240)) && (vx < area[1].x) && (area[0].y < vy + PIXEL(160)) && (vy < area[1].y)) {
      break;
    }
  }

  if (i == 10) {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
  } else {
    s16 left, top, right, bottom;
    SHADOW_BGHOFS(n >> 4) = ((vx - area[0].x) >> 8) + (sGateParams[i][0] << 7);
    SHADOW_BGVOFS(n >> 4) = (vy - area[0].y) >> 8;
    left = (area[0].x - vx) >> 8;
    top = (area[0].y - vy) >> 8;
    right = (area[1].x - vx) >> 8;
    bottom = (area[1].y - vy) >> 8;
    if (left < 0) {
      left = 0;
    } else if (left > DISPLAY_WIDTH - 1) {
      left = DISPLAY_WIDTH - 1;
    }
    if (top < 0) {
      top = 0;
    } else if (top > DISPLAY_HEIGHT - 1) {
      top = DISPLAY_HEIGHT - 1;
    }
    if (right < 1) {
      right = 1;
    } else if (right > DISPLAY_WIDTH) {
      right = DISPLAY_WIDTH;
    }
    if (bottom < 1) {
      bottom = 1;
    } else if (bottom > DISPLAY_HEIGHT) {
      bottom = DISPLAY_HEIGHT;
    }
    gWindowRegBuffer.winH.half[1] = WIN_RANGE2(left, right & 0xFF);
    gWindowRegBuffer.winV.half[1] = WIN_RANGE2(top, bottom & 0xFF);
    Collider_Add(0x8000 + i, 0x2001, &area[0], &sGateHitboxes[sGateParams[i][0]]);
    gVideoRegBuffer.dispcnt |= (n << 8);
  }

  for (i = 0; i < 4; i++) {
    if (CUBE(i) == NULL) {
      CUBE(i) = CreateAnatreCubeKind0((Coords32*)&sCubeCoords[i]);
    }
  }
  for (i = 0; i < 10; i++) {
    if (SWITCH(i) == NULL) {
      SWITCH(i) = CreateAnatreCubeKind1(i, (Coords32*)&sSwitchCoords[i]);
    }
  }
#else
  INCFUNC("asm/func/AnatreForest_Layer6Update.inc");
#endif
}

static void AnatreForest_Layer6Exit(MapLayer* l, const MapDef* _) {
  s16 i;
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xE;
  for (i = 0; i < 4; i++) {
    Solid* cube = CUBE(i);
    if (cube != NULL) {
      cube->flags &= ~DISPLAY;
      cube->flags &= ~FLIPABLE;
      EXIT_BODY(cube);
      SET_SOLID_ROUTINE(cube, ENTITY_DISAPPEAR);
    }
  }
  for (i = 0; i < 10; i++) {
    Solid* sw = SWITCH(i);
    if (sw != NULL) {
      sw->flags &= ~DISPLAY;
      sw->flags &= ~FLIPABLE;
      EXIT_BODY(sw);
      SET_SOLID_ROUTINE(sw, ENTITY_DISAPPEAR);
    }
  }
  if (isSoundPlaying(SE_UNK_10d)) {
    StopSound(SE_UNK_10d);
  }
}

TileAttr AnatreForest_GetTileAt(s32 x, s32 y) {
  if ((x < PIXEL(3840)) && ((y >= PIXEL(320)) && (y < PIXEL(640)))) {
    return gWorld.map.tilemap[(gWorld.map.tilemap[0] * TILE_POS(y + PIXEL(480))) + TILE_POS(x) + 2];
  }
  return 0;
}

void AnatreForest_ClearTile(s32 x, s32 y) {
  if ((y >= PIXEL(320)) && (y < PIXEL(640))) {
    STAGE.redrawTerrain = TRUE;
    PatchTileMap(TILE_POS(x), TILE_POS(y + PIXEL(480)), (const u16*)&sClearTilePatch);
    gWorld.map.tilemap_duty = FALSE;
  }
}

bool16 AnatreForest_IsBreakableBlock(s32 x, s32 y) {
  if ((x >= PIXEL(6720)) && (y >= PIXEL(160) && y < PIXEL(480))) {
    World* w = &gWorld;
    return GET_TILE(&w->map, x >> 12, y >> 12) != GET_TILE(&w->map, x >> 12, (y + PIXEL(640)) >> 12);
  }
  return FALSE;
}

void AnatreForest_BreakBlock(s32 x, s32 y) {
  if (AnatreForest_IsBreakableBlock(x, y)) {
    if (x >= PIXEL(7440)) {
      if (y > PIXEL(256)) {
        x = ((TILE_POS(x) - 1) / 3) * 3 + 1;
        y = ((TILE_POS(y) + 2) / 3) * 3 - 2;
      } else {
        x = ((TILE_POS(x) - 1) / 3) * 3 + 1;
        y = ((TILE_POS(y) + 1) / 3) * 3 - 1;
      }
      PatchTileMap(x, y, (const u16*)&sBreakBlockPatch);
    } else if (x >= PIXEL(6960)) {
      x = ((TILE_POS(x) - 2) / 3) * 3 + 2;
      y = ((TILE_POS(y) - 1) / 3) * 3 + 1;
      PatchTileMap(x, y, (const u16*)&sBreakBlockPatch);
    }
    if (!isSoundPlaying(SE_UNK_41)) {
      PlaySound(SE_UNK_41);
    }
    CreateFallingBlock(0, x << 12, y << 12);
  }
}
