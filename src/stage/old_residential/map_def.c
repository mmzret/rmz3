#include "bg.h"
#include "global.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "layer_renderer.h"
#include "memory.h"
#include "solid.h"
#include "stage/old_residential.h"
#include "world.h"

#define STAGE (gWorld.work.oldResidential)

static const u8 sMushroomFrames[9][2];
static const u8 sWoodFrames[14][2];

static void OldResidential_Init(Coords32*);
static void OldResidential_Update(Coords32*);
static void OldResidential_Draw(Coords32*);
static void OldResidential_Exit(Coords32*);

static const MapFunc sOldResidentialMapRoutine[4] = {
    OldResidential_Init,
    OldResidential_Update,
    OldResidential_Draw,
    OldResidential_Exit,
};

static void OldResidential_Init(Coords32* _) {
  STAGE.leaf = NULL;
  STAGE.foliageBurned = 0;
  STAGE.mushroom1Timer = 0;
  STAGE.mushroom1Step = 0;
  STAGE.mushroom23Timer = 0;
  STAGE.woodTimer = 0;
  STAGE.woodStep = 0;
}

static void OldResidential_Update(Coords32* _) {
  if (STAGE.leaf == NULL) {
    STAGE.leaf = CreateLeafBurn(0);
  }

  if ((TILESET_ID(0) == ST_OLD_RESIDENTIAL) && (TILESET_IDX(0) == 0)) {
    STAGE.mushroom1Timer++;
    if (STAGE.mushroom1Timer == 132) {
      STAGE.mushroom1Timer = 0;
      STAGE.mushroom1Step = 0;
    }

    STAGE.mushroom23Timer++;
    if (STAGE.mushroom23Timer == 48) {
      STAGE.mushroom23Timer = 0;
    }

    STAGE.mushroom23Timer++;
    if (STAGE.mushroom23Timer == 60) {
      STAGE.mushroom23Timer = 0;
    }

    STAGE.woodTimer++;
    if (STAGE.woodTimer == 183) {
      STAGE.woodTimer = 0;
      STAGE.woodStep = 0;
    }
  }
}

static void OldResidential_Draw(Coords32* _) {
  if ((TILESET_ID(0) == ST_OLD_RESIDENTIAL) && (TILESET_IDX(0) == 0)) {
    while (STAGE.mushroom1Timer >= sMushroomFrames[STAGE.mushroom1Step][1]) {
      STAGE.mushroom1Step++;
    }

    LOAD_ANIM_TILES(ANIM_MUSHROOM1, sMushroomFrames[STAGE.mushroom1Step][0]);
    LOAD_ANIM_TILES(ANIM_MUSHROOM2, STAGE.mushroom23Timer / 12);
    LOAD_ANIM_TILES(ANIM_MUSHROOM3, STAGE.mushroom23Timer / 12);
    while (STAGE.woodTimer >= sWoodFrames[STAGE.woodStep][1]) {
      STAGE.woodStep++;
    }
    LOAD_ANIM_TILES(ANIM_WOOD56, sWoodFrames[STAGE.woodStep][0]);
  }
}

static void OldResidential_Exit(Coords32* _) {
  Solid* leaf = STAGE.leaf;
  if (leaf != NULL) {
    leaf->flags &= ~DISPLAY;
    leaf->flags &= ~FLIPABLE;
    EXIT_BODY(leaf);
    SET_SOLID_ROUTINE(leaf, ENTITY_DISAPPEAR);
  }
}

static void OldResidential_Layer2Update(MapLayer*, const MapDef*);
static void OldResidential_Layer2Draw(MapLayer*, const MapDef*);
static void OldResidential_Layer3Update(MapLayer*, const MapDef*);
static void OldResidential_Layer4Update(MapLayer*, const MapDef*);
static void OldResidential_Layer5Update(MapLayer*, const MapDef*);
static void OldResidential_Layer6Update(MapLayer*, const MapDef*);
static void OldResidential_Layer6Draw(MapLayer*, const MapDef*);
static void OldResidential_Layer7Update(MapLayer*, const MapDef*);
static void OldResidential_Layer8Update(MapLayer*, const MapDef*);
static void OldResidential_Layer9Update(MapLayer*, const MapDef*);

static const MapLayerRoutine sOldResidentialLayerRoutine[10] = {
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
             [LAYER_UPDATE] = OldResidential_Layer2Update,
             [LAYER_DRAW] = OldResidential_Layer2Draw,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = OldResidential_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = OldResidential_Layer4Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = OldResidential_Layer5Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = OldResidential_Layer6Update,
             [LAYER_DRAW] = OldResidential_Layer6Draw,
             [LAYER_EXIT] = NULL,
             },
    [7] =
        {
             [LAYER_UPDATE] = OldResidential_Layer7Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [8] =
        {
             [LAYER_UPDATE] = OldResidential_Layer8Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [9] =
        {
             [LAYER_UPDATE] = OldResidential_Layer9Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

static void OldResidential_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT((u16)l->bg >> 4) = (SHADOW_BGCNT((u16)l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
    l->phase++;
  }
}

// 0x0800DECC
static void OldResidential_Layer2Draw(MapLayer* l, const MapDef* _) {
  s32 x, y;
  u32 dx, dy;
  PixelCoords lefttop;
  LayerRenderer* g;

  g = &l->gfx;

  x = (l->viewportLeftTopPixel).x;
  y = (l->viewportLeftTopPixel).y;

  dx = (u32)(x - (l->prevViewportLeftTopPixel).x) + 15;
  dy = (u32)(y - (l->prevViewportLeftTopPixel).y) + 15;

  y += DISPLAY_HEIGHT * 10;

  lefttop.x = ((l->viewportOffset).x >> 8) + x;
  lefttop.y = ((l->viewportOffset).y >> 8) + y;

  if ((dx >= 31) || (dy >= 31) || (STAGE.foliageBurned != 0)) {
    LayerRenderer_RedrawTilemap18x12(g, &lefttop, SCREEN_ADDR(l->bg >> 4), gWorld.map.tilemap);
  } else {
    LayerRenderer_ScrollTilemap(g, &lefttop, SCREEN_ADDR(l->bg >> 4), gWorld.map.tilemap);
  }

  STAGE.foliageBurned = 0;
  LayerRenderer_UpdateBgOfs(g, &gVideoRegBuffer.bgofs[l->bg >> 4]);
}

static void OldResidential_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
    (l->scrollRate).x = 0x100;
    (l->scrollRate).y = 0x80;
    (l->scrollOffset).x = 0;
    (l->scrollOffset).y = 480;
    l->phase++;
  }
}

static void OldResidential_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
    (l->scrollRate).x = 0x100;
    (l->scrollRate).y = 0x0;
    (l->scrollOffset).x = 0;
    (l->scrollOffset).y = 160;
    l->phase++;
  }
}

static void OldResidential_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
    l->phase++;
  }

  if ((l->viewportLeftTopPixel).x < 960) {
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x100;
    (l->scrollOffset).x = 180;
    (l->scrollOffset).y = 0;
  } else if ((l->viewportLeftTopPixel).y > 320) {
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x40;
    (l->scrollOffset).x = 1260;
    (l->scrollOffset).y = 360;
  } else if ((l->viewportLeftTopPixel).x < 1920) {
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x40;
    (l->scrollOffset).x = 1260;
    (l->scrollOffset).y = 120;
  } else {
    (l->scrollRate).x = 0xc0;
    (l->scrollRate).y = 0xc0;
    (l->scrollOffset).x = 540;
    (l->scrollOffset).y = 40;
  }
}

static void OldResidential_Layer6Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(3) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    Bg_LoadMap(n, gBgMapOffsets, BG_OLD_RESIDENTIAL_55, 0, 0);
    l->phase++;
  }
}

// 遠景 (BG3) の絵の上 88 ラインの月の出た夜空は横に動かさず, その下のビル街だけカメラの 1/4 の速さで横に動かす (ラスタースクロール)
static void OldResidential_Layer6Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  s32 y = ((l->viewportLeftTopPixel).y - 960) >> 2;
  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x >> 2;
  SHADOW_BGVOFS(n >> 4) = y;
  if (y < 88) {
    u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
    if (buf != NULL) {
      s32 i;
      Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

      if (y > 0) {
        for (i = 0; i < 88 - y; i++) {
          buf[i] = y << 16;
        }
      } else {
        for (i = 0; i < 88; i++) {
          buf[i] = 0;
        }
      }
      for (; y + i < 88; i++) {
        buf[i] = (88 - i) << 16;
      }
      for (; i < DISPLAY_HEIGHT; i++) {
        buf[i] = *(u32*)&gVideoRegBuffer.bgofs[n >> 4];
      }
    }
  }
}

static void OldResidential_Layer7Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
    l->phase++;
  }
}

static void OldResidential_Layer8Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0;
    (l->scrollRate).y = 0;
    (l->scrollOffset).x = 3120;
    (l->scrollOffset).y = 160;
    l->phase++;
  }
}

static void OldResidential_Layer9Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
    l->phase++;
  }
}

// 0x0800E284
TileAttr OldResidential_GetTileAt(s32 x, s32 y) {
  if (y <= 0x4FFFF) {
    return gWorld.map.tilemap[(gWorld.map.tilemap[0] * ((y + 0x64000) >> 12)) + (x >> 12) + 2];
  }
  return 0;
}

typedef struct {
  TilePatch size;
  TileID data[2 * 1];
} TilePatch2x1;

static const u16 sMtPatch1x1[];

void OldResidential_ClearTile(s32 x, s32 y) {
  bool16 val;
  s32 mx, my;

  if (y < PIXEL(1280)) {
    val = gWorld.map.tilemap_duty;
    mx = TILE_POS(x);
    my = TILE_POS(y + PIXEL(1600));
    PatchTileMap(mx, my, sMtPatch1x1);
    gWorld.map.tilemap_duty = val;
    STAGE.foliageBurned = 1;
  }
}

typedef u16 MtPatch2x1[2 + (2 * 1)];  // [width, height, TileID1, TileID2]
static const MtPatch2x1 sMtPatch2x1s[11];

void OldResidential_RemoveCrumblingRock(Coords32* c) {
  s32 mx = TILE_POS(c->x - PIXEL(16));
  s32 my = TILE_POS(c->y + PIXEL(8));
  if (my < 20) {
    s32 idx = mx - 248;
    PatchTileMap(mx, my, sMtPatch2x1s[idx >> 1]);
  } else if (my > 56) {
    s32 idx = mx - 246;
    PatchTileMap(mx, my, sMtPatch2x1s[10 + (idx >> 1)]);
  } else {
    s32 idx = mx - 242;
    PatchTileMap(mx, my, sMtPatch2x1s[3 + (idx >> 1)]);
  }
}

typedef struct {
  TilePatch size;
  TileID data[2 * 2];
} TilePatch2x2;

static const TilePatch2x2 ALIGNED(2) sDefaultTilePatch2x2;
static const Coords32 sMtPatch2x2Coords[12];
static const TilePatch2x2 sTilePatch2x2s[12];

void FUN_0800e370(Coords32* c) {
  s16 i;
  s32 mx = TILE_POS(c->x - PIXEL(16));
  s32 my = TILE_POS(c->y);

  for (i = 0; i < 12; i++) {
    if ((mx == sMtPatch2x2Coords[i].x) && (my == sMtPatch2x2Coords[i].y)) {
      PatchTileMap(mx, my, (const u16*)&sTilePatch2x2s[i]);
      return;
    }
  }
  PatchTileMap(mx, my, (const u16*)&sDefaultTilePatch2x2);
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// ANIM_MUSHROOM1 の [コマ, そのコマを出し終えるタイマーの値]
static const u8 sMushroomFrames[9][2] = {
    {0, 6  },
    {1, 12 },
    {2, 18 },
    {3, 30 },
    {4, 60 },
    {3, 63 },
    {2, 66 },
    {1, 69 },
    {0, 132},
};

// ANIM_WOOD56 の [コマ, そのコマを出し終えるタイマーの値]
static const u8 sWoodFrames[14][2] = {
    {0, 3  },
    {1, 6  },
    {0, 9  },
    {1, 69 },
    {0, 72 },
    {1, 75 },
    {0, 78 },
    {1, 81 },
    {0, 84 },
    {1, 87 },
    {0, 90 },
    {1, 93 },
    {0, 96 },
    {1, 183},
};

static const u16 sMtPatch1x1[2 + 1 + 1] = {1, 1, 0};  // 0x0833DFDA

static const MtPatch2x1 sMtPatch2x1s[11] = {
    [0] = {2, 1, 0x2B1, 0x2B2}, // [width, height, TileIDs...]
    [1] = {2, 1, 0x264, 0x272},
    [2] = {2, 1, 0x273, 0x274},
    [3] = {2, 1, 0x30D, 0x30D},
    [4] = {2, 1, 0x13B, 0x11E},
    [5] = {2, 1, 0x11F, 0x30A},
    [6] = {2, 1, 0x30D, 0x13B},
    [7] = {2, 1, 286,   287  },
    [8] = {2, 1, 778,   778  },
    [9] = {2, 1, 689,   690  },
    [10] = {2, 1, 612,   626  },
};  // 0x0833DFE2

static const TilePatch2x2 ALIGNED(2) sDefaultTilePatch2x2 = {
  size : {w : 2, h : 2},
  data : {0, 0, 0, 0},
};  // 0x0833E03A

static const Coords32 sMtPatch2x2Coords[12] = {
    {109, 27},
    {115, 27},
    {120, 15},
    {126, 15},
    {125, 39},
    {125, 41},
    {125, 43},
    {125, 45},
    {144, 77},
    {367, 33},
    {369, 33},
    {371, 33},
};

static const TilePatch2x2 sTilePatch2x2s[12] = {
    [0] = {
           size : {w : 2, h : 2},
           data : {272, 1344, 256, 1348},
           },
    [1] = {
           size : {w : 2, h : 2},
           data : {197, 197, 181, 181},
           },
    [2] = {
           size : {w : 2, h : 2},
           data : {236, 237, 252, 253},
           },
    [3] = {
           size : {w : 2, h : 2},
           data : {236, 237, 252, 253},
           },
    [4] = {
           size : {w : 2, h : 2},
           data : {1296, 1219, 1344, 197},
           },
    [5] = {
           size : {w : 2, h : 2},
           data : {1344, 197, 1344, 197},
           },
    [6] = {
           size : {w : 2, h : 2},
           data : {1344, 197, 1344, 197},
           },
    [7] = {
           size : {w : 2, h : 2},
           data : {1344, 197, 1344, 197},
           },
    [8] = {
           size : {w : 2, h : 2},
           data : {315, 286, 315, 286},
           },
    [9] = {
           size : {w : 2, h : 2},
           data : {1376, 870, 1376, 870},
           },
    [10] = {
           size : {w : 2, h : 2},
           data : {869, 870, 869, 870},
           },
    [11] = {
           size : {w : 2, h : 2},
           data : {869, 870, 869, 870},
           },
};

#undef STAGE
