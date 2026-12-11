#include "bg.h"
#include "global.h"
#include "graphics/bg.h"
#include "intr.h"
#include "memory.h"
#include "stage/snowy_plains.h"
#include "world.h"

static TileShift sSnowyPlainTileShift1 = {
    0,
    80,  // x16, y16
    240,
    69,  // width, height
};  // 0x080FECCC
static TileShift sSnowyPlainTileShift2 = {
    240,
    110,  // x16, y16
    150,
    49,  // width, height
};  // 0x080FECD4

static void SnowyPlains_Init(Coords32*);
static void SnowyPlains_Update(Coords32*);
static void SnowyPlains_Draw(Coords32*);
static void SnowyPlains_Exit(Coords32*);

static const MapFunc sSnowyPlainsMapRoutine[4] = {
    SnowyPlains_Init,
    SnowyPlains_Update,
    SnowyPlains_Draw,
    SnowyPlains_Exit,
};

static void SnowyPlains_Init(Coords32* _) {
  TileShift shift1 = sSnowyPlainTileShift1;
  TileShift shift2 = sSnowyPlainTileShift2;
  ShiftTiles(0, 81, &shift1);
  ShiftTiles(240, 111, &shift2);
}

static void SnowyPlains_Update(Coords32* _) { return; }

static void SnowyPlains_Draw(Coords32* _) { return; }

static void SnowyPlains_Exit(Coords32* _) { return; }

static void SnowyPlains_Layer2Update(MapLayer*, const MapDef*);
static void SnowyPlains_Layer3Update(MapLayer*, const MapDef*);
static void SnowyPlains_Layer4Update(MapLayer*, const MapDef*);
static void SnowyPlains_Layer4Draw(MapLayer*, const MapDef*);
static void SnowyPlains_Layer5Update(MapLayer*, const MapDef*);
static void SnowyPlains_Layer5Draw(MapLayer*, const MapDef*);
static void SnowyPlains_Layer6Update(MapLayer*, const MapDef*);
static void SnowyPlains_Layer6Draw(MapLayer*, const MapDef*);
static void SnowyPlains_Layer7Update(MapLayer*, const MapDef*);

static const MapLayerRoutine sSnowyPlainsLayerRoutine[8] = {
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
             [LAYER_UPDATE] = SnowyPlains_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = SnowyPlains_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = SnowyPlains_Layer4Update,
             [LAYER_DRAW] = SnowyPlains_Layer4Draw,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = SnowyPlains_Layer5Update,
             [LAYER_DRAW] = SnowyPlains_Layer5Draw,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = SnowyPlains_Layer6Update,
             [LAYER_DRAW] = SnowyPlains_Layer6Draw,
             [LAYER_EXIT] = NULL,
             },
    [7] =
        {
             [LAYER_UPDATE] = SnowyPlains_Layer7Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

static void SnowyPlains_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    l->phase++;
  }
}

static void SnowyPlains_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    (l->scrollRate).x = 0x60, (l->scrollRate).y = 0x60;
    (l->scrollOffset).x = 150, (l->scrollOffset).y = 100;
    l->phase++;
  }
}

// 0x08012B9C
static void SnowyPlains_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_SNOWY_PLAINS_78), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->phase++;
  }
}

// 遠景 (BG3) を走査線ごとにずらし, 帯ごとに違う速さで動かす, 途中の 1 帯は上下の帯の間を斜めにつなぐ (ラスタースクロール)
// 残差は傾きの帯 (Ocean_Layer3Draw と同じ): 原典は j = (103 - i) - prev を 1 ずつ進めつつ掛け算は毎回 (こちらは掛け算まで足し算に直るか, j が 103 - prev に組み直される), その分の割り当てと spill, Tier A-C は試済 (j の置き場所と式の組み方, 傾きを Coords32 に), 未: Tier D
NON_MATCH static void SnowyPlains_Layer4Draw(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  s32 i = DISPLAY_HEIGHT - 1;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 j, slopeX, slopeY;
    u16 x;
    s16 nearX, prev, cur;

    gIntrManager.nextRasterDma.src = (u32)buf;
    gIntrManager.nextRasterDma.dst = REG_ADDR_BG3HOFS;
    gIntrManager.nextRasterDma.cnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_32BIT) << 16) | 1;

    x = Q8_MUL_FLOOR((l->viewportLeftTopPixel).x, Q8(0.75));
    cur = Q8_MUL_FLOOR((l->viewportLeftTopPixel).y - 160, Q8(0.75)) - 344;
    for (; (i >= 0) && (cur + i > 255); i--) {
      buf[i] = (255 - i) << 16;
    }
    for (; (i >= 0) && (cur + i > 176); i--) {
      buf[i] = (cur << 16) | x;
    }

    x = Q8_MUL_FLOOR((l->viewportLeftTopPixel).x, Q8(0.625));
    cur = Q8_MUL_FLOOR((l->viewportLeftTopPixel).y - 160, Q8(0.69)) - 304;
    for (; (i >= 0) && (cur + i > 176); i--) {
      buf[i] = (176 - i) << 16;
    }
    for (; (i >= 0) && (cur + i > 120); i--) {
      buf[i] = (cur << 16) | x;
    }

    x = Q8_MUL_FLOOR((l->viewportLeftTopPixel).x - 2880, Q8(0.75));
    cur = Q8_MUL_FLOOR((l->viewportLeftTopPixel).y - 160, Q8(0.75)) - 328;
    for (; (i >= 0) && (cur + i > 120); i--) {
      buf[i] = (120 - i) << 16;
    }
    for (; (i >= 0) && (cur + i > 103); i--) {
      buf[i] = (cur << 16) | x;
    }

    nearX = x;
    prev = cur;
    x = ((l->viewportLeftTopPixel).x - 2880) / 3;
    cur = ((l->viewportLeftTopPixel).y - 160) / 3 - 147;
    slopeX = ((nearX - (s16)x) << 12) / (cur - prev + 50);
    slopeY = 0x32000 / (cur - prev + 50) - 0x1000;
    j = 103 - i - prev;
    for (; (i >= 0) && (cur + i > 53); i--) {
      buf[i] = ((prev - ((j * slopeY) >> 12)) << 16) | ((nearX - ((slopeX * j) >> 12)) & 0xFFFF);
      j++;
    }
    for (; (i >= 0) && (cur + i > 47); i--) {
      buf[i] = (cur << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 2;
    cur = (((l->viewportLeftTopPixel).y - 160) >> 2) - 40;
    for (; (i >= 0) && (cur + i > 47); i--) {
      buf[i] = (47 - i) << 16;
    }
    for (; (i >= 0) && (cur + i > 16); i--) {
      buf[i] = (cur << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 3;
    for (; (i >= 0) && (cur + i > 16); i--) {
      buf[i] = (16 - i) << 16;
    }
    for (; (i >= 0) && (cur + i > 7); i--) {
      buf[i] = (cur << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 4;
    for (; (i >= 0) && (cur + i > 0); i--) {
      buf[i] = (cur << 16) | x;
    }
    for (; i >= 0; i--) {
      buf[i] = (0 - i) << 16;
    }
  }
#else
  INCFUNC("asm/func/SnowyPlains_Layer4Draw.inc");
#endif
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

typedef u16 MtPatch2x1[2 + (2 * 1)];  // [width, height, TileID1, TileID2]

// 崩れる雪を消した後のタイル, [0] は何もない場所
static const MtPatch2x1 sCrumblingSnowPatches[4] = {
    [0] = {2, 1, 0x000, 0x000},
    [1] = {2, 1, 0x000, 0x217},
    [2] = {2, 1, 0x1D2, 0x1D3},
    [3] = {2, 1, 0x217, 0x000},
};

static void SnowyPlains_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_SNOWY_PLAINS_77), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->phase++;
  }
}

// 遠景 (BG3) を走査線ごとにずらし, 上の帯ほど遅く横に流す, 下の帯は縦もカメラの 1/16, 上の帯は 1/32 の速さで動かす (ラスタースクロール)
// 残差は l と 区間 2 の y << 16 の一時値 (r9/r8) の入れ替えのみ, Tier A-C は試済 (宣言順と置き場所, x と y の分割, 項の順, 早期 return, DMA 設定や Malloc を static inline に出す形), 未: Tier D
NON_MATCH static void SnowyPlains_Layer5Draw(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  s32 i = DISPLAY_HEIGHT - 1;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    u16 x;
    s16 y;

    gIntrManager.nextRasterDma.src = (u32)buf;
    gIntrManager.nextRasterDma.dst = REG_ADDR_BG3HOFS;
    gIntrManager.nextRasterDma.cnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_32BIT) << 16) | 1;

    x = (l->viewportLeftTopPixel).x >> 1;
    y = (((l->viewportLeftTopPixel).y - 800) >> 4) - 96;
    for (; (i >= 0) && (y + i > 143); i--) {
      buf[i] = (143 - i) << 16;
    }
    for (; (i >= 0) && (y + i > 79); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 2;
    y = (((l->viewportLeftTopPixel).y - 800) >> 5) - 32;
    for (; (i >= 0) && (y + i > 79); i--) {
      buf[i] = (79 - i) << 16;
    }
    for (; (i >= 0) && (y + i > 47); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 3;
    for (; (i >= 0) && (y + i > 39); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 4;
    for (; (i >= 0) && (y + i > 31); i--) {
      buf[i] = (y << 16) | x;
    }
    for (; i >= 0; i--) {
      buf[i] = (16 - i) << 16;
    }
  }
#else
  INCFUNC("asm/func/SnowyPlains_Layer5Draw.inc");
#endif
}

static void SnowyPlains_Layer6Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_SNOWY_PLAINS_77), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->phase++;
  }
}

// 遠景 (BG3) を走査線ごとにずらし, 上の帯ほど遅く横に流す (ラスタースクロール)
// 残差は buf と x (r6/r5) の入れ替えのみ, Tier A-C は試済 (宣言順と置き場所, x の分割, x の型, 項の順, 早期 return), 未: Tier D
NON_MATCH static void SnowyPlains_Layer6Draw(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  s32 i = DISPLAY_HEIGHT - 1;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    u16 x;
    s16 y;

    gIntrManager.nextRasterDma.src = (u32)buf;
    gIntrManager.nextRasterDma.dst = REG_ADDR_BG3HOFS;
    gIntrManager.nextRasterDma.cnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_32BIT) << 16) | 1;

    x = (l->viewportLeftTopPixel).x >> 2;
    y = (((l->viewportLeftTopPixel).y - 800) >> 5) - 32;
    for (; (i >= 0) && (y + i > 79); i--) {
      buf[i] = (79 - i) << 16;
    }
    for (; (i >= 0) && (y + i > 47); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 3;
    for (; (i >= 0) && (y + i > 39); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 4;
    for (; (i >= 0) && (y + i > 31); i--) {
      buf[i] = (y << 16) | x;
    }
    for (; i >= 0; i--) {
      buf[i] = (16 - i) << 16;
    }
  }
#else
  INCFUNC("asm/func/SnowyPlains_Layer6Draw.inc");
#endif
}

static void SnowyPlains_Layer7Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    l->phase++;
  }
}

// 崩れる雪の足場 (SOLID_CRUMBLING_SNOW) が崩れたあと, 地形の雪 2 段を消す, 場所によっては残る地形のタイルに差し替える
void SnowyPlains_RemoveCrumblingSnow(Coords32* c) {
  s32 mx = TILE_POS(c->x - PIXEL(8));
  s32 my = TILE_POS(c->y + PIXEL(8));
  if (mx == 395) {
    PatchTileMap(mx, my, sCrumblingSnowPatches[1]);
    PatchTileMap(mx, my + 1, sCrumblingSnowPatches[1]);
  } else if (mx == 403) {
    PatchTileMap(mx, my, sCrumblingSnowPatches[1]);
    PatchTileMap(mx, my + 1, sCrumblingSnowPatches[1]);
  } else if (mx == 427) {
    PatchTileMap(mx, my, sCrumblingSnowPatches[2]);
    PatchTileMap(mx, my + 1, sCrumblingSnowPatches[2]);
  } else if (mx == 441) {
    PatchTileMap(mx, my, sCrumblingSnowPatches[3]);
    PatchTileMap(mx, my + 1, sCrumblingSnowPatches[3]);
  } else {
    PatchTileMap(mx, my, sCrumblingSnowPatches[0]);
    PatchTileMap(mx, my + 1, sCrumblingSnowPatches[0]);
  }
}
