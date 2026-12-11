#include "bg.h"
#include "gfx.h"
#include "global.h"
#include "graphics/tileset.h"
#include "palette_animation.h"
#include "quake.h"
#include "score.h"
#include "solid.h"
#include "stagerun.h"
#include "world.h"

#define SWAP(a, b, temp) \
  {                      \
    temp = a;            \
    a = b;               \
    b = temp;            \
  }

void CreateLavaRiverPlatform(u32, u32);

#define STAGE (gWorld.work.volcano)

static const Coords32 sLavaRiverPlatformCoords[2][6];

Solid* CreateVolcanoContainer(u8, s32, s32);

static const u8 sEruptionFrames[18][2];
static void Volcano_Init(Coords32*);
static void Volcano_Update(Coords32*);
static void Volcano_Draw(Coords32*);
static void Volcano_Exit(Coords32*);

static const MapFunc sVolcanoMapRoutine[4] = {
    Volcano_Init,
    Volcano_Update,
    Volcano_Draw,
    Volcano_Exit,
};

static void Volcano_Init(Coords32* _) {
  STAGE.unk_000 = 0;
  STAGE.unk_004 = 0;
  STAGE.coffins[0] = NULL;
  STAGE.coffins[1] = NULL;
}

static void Volcano_Update(Coords32* c) {
  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.unk_000 & (1 << 0)) == 0) {
      STAGE.unk_000 |= 1;
      StartPaletteAnimation(PANIM_49, 0);
      StartPaletteAnimation(PANIM_50, 0);
      STAGE.unk_001 = 0;
    }
    StepPaletteAnimation(PANIM_49);
    StepPaletteAnimation(PANIM_50);
    STAGE.unk_001++;
    if (STAGE.unk_001 == 45) {
      STAGE.unk_001 = 0;
    }
  } else if (STAGE.unk_000 & 1) {
    STAGE.unk_000 ^= 1;
    RemovePaletteAnimation(PANIM_49);
    RemovePaletteAnimation(PANIM_50);
  }

  if ((TILESET_ID(1) == ST_VOLCANO) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.unk_000 & (1 << 1)) == 0) {
      STAGE.unk_000 |= (1 << 1);
      StartPaletteAnimation(PANIM_60, 0);
    }
    StepPaletteAnimation(PANIM_60);
  } else if (STAGE.unk_000 & (1 << 1)) {
    STAGE.unk_000 ^= (1 << 1);
    RemovePaletteAnimation(PANIM_60);
  }

  if ((TILESET_ID(1) == ST_VOLCANO) && (TILESET_IDX(1) == 2)) {
    if ((STAGE.unk_000 & (1 << 2)) == 0) {
      STAGE.unk_000 |= (1 << 2);
      StartPaletteAnimation(PANIM_51, 0);
      StartPaletteAnimation(PANIM_52, 0);
      STAGE.unk_002 = 0;
    }
    StepPaletteAnimation(PANIM_51);
    StepPaletteAnimation(PANIM_52);
    STAGE.unk_002++;
    if (STAGE.unk_002 == 16) {
      STAGE.unk_002 = 0;
    }
  } else if (STAGE.unk_000 & (1 << 2)) {
    STAGE.unk_000 ^= (1 << 2);
    RemovePaletteAnimation(PANIM_51);
    RemovePaletteAnimation(PANIM_52);
  }

  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 3)) {
    if ((STAGE.unk_000 & (1 << 3)) == 0) {
      STAGE.unk_000 |= (1 << 3);
      StartPaletteAnimation(PANIM_50, 0);
      StartPaletteAnimation(PANIM_53, 0);
      StartPaletteAnimation(PANIM_54, 0);
      StartPaletteAnimation(PANIM_55, 0);
      StartPaletteAnimation(PANIM_56, 0);
      StartPaletteAnimation(PANIM_57, 0);
      STAGE.unk_001 = 0;
    }
    StepPaletteAnimation(PANIM_50);
    StepPaletteAnimation(PANIM_53);
    StepPaletteAnimation(PANIM_54);
    StepPaletteAnimation(PANIM_55);
    StepPaletteAnimation(PANIM_56);
    StepPaletteAnimation(PANIM_57);
    STAGE.unk_001++;
    if (STAGE.unk_001 == 45) {
      STAGE.unk_001 = 0;
    }
  } else if (STAGE.unk_000 & (1 << 3)) {
    STAGE.unk_000 ^= (1 << 3);
    RemovePaletteAnimation(PANIM_50);
    RemovePaletteAnimation(PANIM_53);
    RemovePaletteAnimation(PANIM_54);
    RemovePaletteAnimation(PANIM_55);
    RemovePaletteAnimation(PANIM_56);
    RemovePaletteAnimation(PANIM_57);
  }

  if ((TILESET_ID(1) == ST_VOLCANO) && (TILESET_IDX(1) == 4)) {
    if ((STAGE.unk_000 & (1 << 4)) == 0) {
      STAGE.unk_000 |= (1 << 4);
      StartPaletteAnimation(PANIM_58, 0);
      STAGE.unk_002 = 0;
      STAGE.unk_003 = 0;
    }
    StepPaletteAnimation(PANIM_58);
    STAGE.unk_002++;
    if (STAGE.unk_002 == 45) {
      STAGE.unk_002 = 0;
    }
    STAGE.unk_003++;
    if (STAGE.unk_003 == 16) {
      STAGE.unk_003 = 0;
    }
  } else if (STAGE.unk_000 & (1 << 4)) {
    STAGE.unk_000 ^= (1 << 4);
    RemovePaletteAnimation(PANIM_58);
  }

  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 5)) {
    if ((STAGE.unk_000 & (1 << 5)) == 0) {
      STAGE.unk_000 |= (1 << 5);
      StartPaletteAnimation(PANIM_53, 0);
      StartPaletteAnimation(PANIM_54, 0);
      StartPaletteAnimation(PANIM_56, 0);
      StartPaletteAnimation(PANIM_57, 0);
      STAGE.unk_001 = 0;
    }
    StepPaletteAnimation(PANIM_53);
    StepPaletteAnimation(PANIM_54);
    StepPaletteAnimation(PANIM_56);
    StepPaletteAnimation(PANIM_57);
    STAGE.unk_001++;
    if (STAGE.unk_001 == 32) {
      STAGE.unk_001 = 0;
    }
  } else if (STAGE.unk_000 & (1 << 5)) {
    STAGE.unk_000 ^= (1 << 5);
    RemovePaletteAnimation(PANIM_53);
    RemovePaletteAnimation(PANIM_54);
    RemovePaletteAnimation(PANIM_56);
    RemovePaletteAnimation(PANIM_57);
  }

  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 6)) {
    if ((STAGE.unk_000 & (1 << 6)) == 0) {
      STAGE.unk_000 |= (1 << 6);
      StartPaletteAnimation(PANIM_59, 0);
    }
    StepPaletteAnimation(PANIM_59);
  } else if (STAGE.unk_000 & (1 << 6)) {
    STAGE.unk_000 ^= (1 << 6);
    RemovePaletteAnimation(PANIM_59);
  }

  if ((c->x >= PIXEL(7680)) && (c->x < PIXEL(11280))) {
    if (STAGE.coffins[0] == NULL) {
      STAGE.coffins[0] = CreateVolcanoContainer(0, PIXEL(7992), PIXEL(448));
    }
    if (STAGE.coffins[1] == NULL) {
      STAGE.coffins[1] = CreateVolcanoContainer(1, PIXEL(8376), PIXEL(592));
    }
  } else {
    Solid* p;
    if (p = STAGE.coffins[0], p != NULL) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      STAGE.coffins[0] = NULL;
    }
    if (p = STAGE.coffins[1], p != NULL) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      STAGE.coffins[1] = NULL;
    }
  }

  STAGE.unk_004++;
}

// 0x0800C394
static void Volcano_Draw(Coords32* _) {
  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 0)) {
    LOAD_ANIM_TILES(ANIM_LAVA0, STAGE.unk_001 / 9);
  }
  if ((TILESET_ID(1) == ST_VOLCANO) && (TILESET_IDX(1) == 2)) {
    LOAD_ANIM_TILES(ANIM_SPIKE_SCREW, STAGE.unk_002 / 4);
  }
  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 3)) {
    LOAD_ANIM_TILES(ANIM_LAVA0, STAGE.unk_001 / 9);
  }
  if ((TILESET_ID(1) == ST_VOLCANO) && (TILESET_IDX(1) == 4)) {
    LOAD_ANIM_TILES(ANIM_LAVA_GLASS, STAGE.unk_002 / 9);
    LOAD_ANIM_TILES(ANIM_VOLCANO_14, STAGE.unk_003 / 4);
  }
  if ((TILESET_ID(0) == ST_VOLCANO) && (TILESET_IDX(0) == 5)) {
    LOAD_ANIM_TILES(ANIM_LAVA_RIVER, STAGE.unk_001 / 8);
  }
}

// 0x0800C5B4
static void Volcano_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_49);
  RemovePaletteAnimation(PANIM_50);
  RemovePaletteAnimation(PANIM_51);
  RemovePaletteAnimation(PANIM_52);
  RemovePaletteAnimation(PANIM_53);
  RemovePaletteAnimation(PANIM_54);
  RemovePaletteAnimation(PANIM_55);
  RemovePaletteAnimation(PANIM_56);
  RemovePaletteAnimation(PANIM_57);
  RemovePaletteAnimation(PANIM_58);
  RemovePaletteAnimation(PANIM_59);
  RemovePaletteAnimation(PANIM_60);
}

static void Volcano_Layer2Update(MapLayer*, const MapDef*);
static void Volcano_Layer3Update(MapLayer*, const MapDef*);
static void Volcano_Layer4Update(MapLayer*, const MapDef*);
static void Volcano_Layer5Update(MapLayer*, const MapDef*);
static void Volcano_Layer5Draw(MapLayer*, const MapDef*);
static void Volcano_Layer6Update(MapLayer*, const MapDef*);
static void Volcano_Layer6Draw(MapLayer*, const MapDef*);
static void Volcano_Layer7Update(MapLayer*, const MapDef*);
static void Volcano_Layer7Exit(MapLayer*, const MapDef*);
static void Volcano_Layer8Update(MapLayer*, const MapDef*);
static void Volcano_Layer8Exit(MapLayer*, const MapDef*);

static const MapLayerRoutine sVolcanoLayerRoutine[9] = {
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
             [LAYER_UPDATE] = Volcano_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = Volcano_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = Volcano_Layer4Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = Volcano_Layer5Update,
             [LAYER_DRAW] = Volcano_Layer5Draw,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = Volcano_Layer6Update,
             [LAYER_DRAW] = Volcano_Layer6Draw,
             [LAYER_EXIT] = NULL,
             },
    [7] =
        {
             [LAYER_UPDATE] = Volcano_Layer7Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = Volcano_Layer7Exit,
             },
    [8] =
        {
             [LAYER_UPDATE] = Volcano_Layer8Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = Volcano_Layer8Exit,
             },
};

// 0x0800C604
static void Volcano_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0x80;
    (l->scrollRate).y = 0x80;
    (l->scrollOffset).x = 0xc6c;
    (l->scrollOffset).y = 0xc0;
    l->phase++;
  }
}

static void Volcano_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0x80;
    (l->scrollRate).y = 0x80;
    (l->scrollOffset).x = 0x12c0;
    (l->scrollOffset).y = 0xc0;
    l->phase++;
  }
}

static void Volcano_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT((u16)l->bg >> 4) = (SHADOW_BGCNT((u16)l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x40;
    (l->scrollOffset).x = 0xcc;
    if (!(gClearedMissions & (1 << ST_MISSILE_FACTORY))) {
      (l->scrollOffset).y = 0x168;
    } else {
      (l->scrollOffset).y = 0x348;
    }
    l->phase++;
  }
}

Enemy* CreateVolcanoBomb(s32, s32);

// 200 対 202 命令 (前の下書きは 190), l->bg を関数の頭で 1 度だけ読んで使い回す形にした
// 残差: 原典は 220 を関数の頭で r5 に置き, 噴火の区間の判定を (x + 220 - 1508) < 220 と (x + 220 - 1916) < 220 で行う (定数を畳まない), 末尾の DISPCNT の値 (n << 8) を r8 に先に作る, l が r7 (こちらは r6)
// 試済: 幅を const 変数に置いて同じ式で比べる (畳まれて変わらない), 未: 幅を const でない変数か引数から作る, Tier C
NON_MATCH static void Volcano_Layer5Update(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  const u16 n = l->bg;
  u16 i;
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
      (l->scrollRate).x = 0xc0;
      (l->scrollRate).y = 0xc0;
      (l->scrollOffset).x = 0x168;
      (l->scrollOffset).y = 0x78;
      l->unk_10 = 0;
      l->unk_12 = 0;
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if ((((l->viewportLeftTopPixel).x >= 1288) && ((l->viewportLeftTopPixel).x <= 1507)) || (((l->viewportLeftTopPixel).x >= 1696) && ((l->viewportLeftTopPixel).x <= 1915))) {
        PlaySound(SE_ERUPTION);
        AppendQuake(8, &CAM->pos);
        l->phase++;
      }
      break;
    }
    case 2: {
      s32 j;
      u8 arr[7];
      l->unk_10++;
      if (l->unk_10 == 48) {
        for (i = 0; i < 7; i++) {
          arr[i] = i;
        }
        for (j = 0; j < 16; j++) {
          u8 temp;
          u8 a = RANDOM(gRng) % 7;
          u8 b = RANDOM(gRng) % 7;
          SWAP(arr[a], arr[b], temp);
        }
        for (i = 0; i < 3; i++) {
          (l->work).volcano.eruptionX[i] = PIXEL((l->viewportLeftTopPixel).x + (arr[i] * 32) + 24);
        }
        CreateVolcanoBomb((l->work).volcano.eruptionX[0], PIXEL((l->viewportLeftTopPixel).y));
      } else if (l->unk_10 == 64) {
        CreateVolcanoBomb((l->work).volcano.eruptionX[1], PIXEL((l->viewportLeftTopPixel).y));
      } else if (l->unk_10 == 80) {
        CreateVolcanoBomb((l->work).volcano.eruptionX[2], PIXEL((l->viewportLeftTopPixel).y));
      }

      if (l->unk_10 == 160) {
        l->unk_10 = 0;
        l->unk_12 = 0;
        l->phase--;
      }
      break;
    }
  }
  if ((l->viewportLeftTopPixel).x < 1088) {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
  } else {
    gVideoRegBuffer.dispcnt |= n << 8;
  }
#else
  INCFUNC("asm/func/Volcano_Layer5Update.inc");
#endif
}

static void Volcano_Layer5Draw(MapLayer* l, const MapDef* mapDef) {
  for (; l->unk_10 >= sEruptionFrames[l->unk_12][1]; l->unk_12++) {
  }
  LOAD_ANIM_TILES(ANIM_ERUPTION, sEruptionFrames[l->unk_12][0]);
  MapLayer_DrawGeneral(l, mapDef);
}

static void Volcano_Layer6Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;

  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->screenBase | BGCNT_PRIORITY(3) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;

    {
      u32 val = 0x40404040;
      void* dst = SCREEN_ADDR(n >> 4);
      MemFill32(val, dst, BG_SCREEN_SIZE * 2);
    }
    l->unk_10 = 0;
    l->phase++;
  }
  if (++l->unk_10 == 48) {
    l->unk_10 = 0;
  }
}

static void Volcano_Layer6Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  const s32 idx = l->unk_10 / 6;
  Bg_LoadMap(n, gBgMapOffsets, BG_VOLCANO_47 + idx, 7, 2 + ((l->unk_10 & 1) << 5));

  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x - PIXEL(45);
  SHADOW_BGVOFS(n >> 4) = (l->viewportLeftTopPixel).y - 0x140 + ((l->unk_10 & 1) << 8);
}

static void Volcano_Layer7Update(MapLayer* l, const MapDef* _) {
  u16 n;

  if (l->phase == 0) {
    StartPaletteAnimation(PANIM_61, 0x300);
    l->unk_10 = 0;
    l->phase++;
  }

  l->unk_10++;
  if (l->unk_10 == 48 * 3) {
    l->unk_10 = 0;
  }

  n = l->unk_10 % 48;
  if (n == 0) {
    if (l->unk_10 < 48) {
      CreateLavaRiverPlatform(sLavaRiverPlatformCoords[0][0].x, sLavaRiverPlatformCoords[0][0].y);
      CreateLavaRiverPlatform(sLavaRiverPlatformCoords[0][3].x, sLavaRiverPlatformCoords[0][3].y);

    } else if (l->unk_10 < 48 * 2) {
      CreateLavaRiverPlatform(sLavaRiverPlatformCoords[0][1].x, sLavaRiverPlatformCoords[0][1].y);
      CreateLavaRiverPlatform(sLavaRiverPlatformCoords[0][4].x, sLavaRiverPlatformCoords[0][4].y);

    } else {
      CreateLavaRiverPlatform(sLavaRiverPlatformCoords[0][2].x, sLavaRiverPlatformCoords[0][2].y);
      CreateLavaRiverPlatform(sLavaRiverPlatformCoords[0][5].x, sLavaRiverPlatformCoords[0][5].y);
    }
  }

  StepPaletteAnimation(PANIM_61);
}

static void Volcano_Layer7Exit(MapLayer* l, const MapDef* _) {
  RemovePaletteAnimation(PANIM_61);
  return;
}

static void Volcano_Layer8Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    StartPaletteAnimation(PANIM_61, 0x300);
    l->unk_10 = 0;
    l->unk_12 = 0;
    l->phase++;
  }

  l->unk_10++;
  if (l->unk_10 == 48 * 3) {
    l->unk_10 = 0;
  }

  if (l->unk_10 == 0) {
    const Coords32* coords = sLavaRiverPlatformCoords[1];
    CreateLavaRiverPlatform(coords[0].x, coords[0].y);
    CreateLavaRiverPlatform(coords[1].x, coords[1].y);
    CreateLavaRiverPlatform(coords[2].x, coords[2].y);
  }

  l->unk_12++;
  if (l->unk_12 == 48 * 2) {
    l->unk_12 = 0;
  }

  if (l->unk_12 == 0) {
    const Coords32* coords = sLavaRiverPlatformCoords[1];
    CreateLavaRiverPlatform(coords[4].x, coords[5].y);
  }
  if (l->unk_12 == 48) {
    const Coords32* coords = sLavaRiverPlatformCoords[1];
    CreateLavaRiverPlatform(coords[3].x, coords[5].y);
    CreateLavaRiverPlatform(coords[5].x, coords[5].y);
  }

  StepPaletteAnimation(PANIM_61);
}

static void Volcano_Layer8Exit(MapLayer* l, const MapDef* _) {
  RemovePaletteAnimation(PANIM_61);
  return;
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// ANIM_ERUPTION の [コマ, そのコマを出し終えるタイマーの値]
static const u8 sEruptionFrames[18][2] = {
    {0, 1  },
    {1, 7  },
    {2, 11 },
    {3, 15 },
    {4, 19 },
    {2, 23 },
    {3, 27 },
    {4, 31 },
    {2, 35 },
    {3, 39 },
    {4, 43 },
    {2, 47 },
    {3, 51 },
    {4, 55 },
    {5, 64 },
    {6, 73 },
    {0, 160},
    {0, 0  },
};

static const Coords32 sLavaRiverPlatformCoords[2][6] = {
    {
     {PIXEL(6424), PIXEL(272)},
     {PIXEL(6552), PIXEL(272)},
     {PIXEL(6680), PIXEL(272)},
     {PIXEL(6808), PIXEL(272)},
     {PIXEL(6936), PIXEL(272)},
     {PIXEL(7064), PIXEL(272)},
     },
    {
     {PIXEL(9816), PIXEL(272)},
     {PIXEL(9976), PIXEL(272)},
     {PIXEL(10136), PIXEL(272)},
     {PIXEL(10296), PIXEL(272)},
     {PIXEL(10456), PIXEL(272)},
     {PIXEL(10616), PIXEL(272)},
     },
};

#undef STAGE
