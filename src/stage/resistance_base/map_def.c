#include "bg.h"
#include "blend.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "mod.h"
#include "palette_animation.h"
#include "stagerun.h"
#include "tileset_anims.h"
#include "world.h"

#define STAGE (gWorld.work.rBase)
#define TRANSFER_STEP (gWorld.state[0])  // 転送の演出の進み, 拠点に戻るスクリプトが転送の始まりで 1 (SET_STAGE_STATE(0, 1)), ゼロが現れたら 2 (SET_STAGE_STATE(0, 2)) にし, 演出が終わると Layer2Update が 0 に戻す

// ResistanceBaseState.activePanims, 動かしているパレットアニメの組
enum ResistanceBasePanims {
  PANIMS_TILESET0_1 = 1 << 0,  // tilesets[0] が 1 番のとき, PANIM_106
  PANIMS_TILESET0_4 = 1 << 1,  // tilesets[0] が 4 番のとき, PANIM_104
};

static void ResistanceBase_Init(Coords32*);
static void ResistanceBase_Update(Coords32*);
static void ResistanceBase_Draw(Coords32*);
static void ResistanceBase_Exit(Coords32*);

enum ResistanceBaseWeather {
  SUNNY,
  NIGHT,
  SNOWY,
  SUNSET,
};

void CreateSnow(Coords32*, u32);

static const MapFunc sResistanceBaseMapRoutine[4] = {
    ResistanceBase_Init,
    ResistanceBase_Update,
    ResistanceBase_Draw,
    ResistanceBase_Exit,
};  // 0x083472E8

// 0x080160BC
static void ResistanceBase_Init(Coords32* _) {
  TRANSFER_STEP = 0;
  gWorld.state[1] = 0;

  STAGE.activePanims = 0;
  STAGE.weather = gSystemSaveData.weather;
  STAGE.snowTimer = 0;
  if (gStageRun.id == ST_WEILS_LABO) {
    STAGE.weather = SUNSET;  // sunset
  }

  if (FLAG(gSystemSaveData.flags, MOD_ANDREW_1UP)) {
    LoadChunk(5, 6, 7);
  }
  if (FLAG(gSystemSaveData.flags, MOD_FLOWER)) {
    LoadChunk(6, 2, 86);
    LoadChunk(6, 3, 87);
    LoadChunk(7, 3, 88);
  }
};

// 0x08016154
static void ResistanceBase_Update(Coords32* c) {
  if ((TILESET_ID(0) == ST_BASE) && (TILESET_IDX(0) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_1;
      StartPaletteAnimation(PANIM_106, 0);
    }
    StepPaletteAnimation(PANIM_106);

  } else if (STAGE.activePanims & PANIMS_TILESET0_1) {
    RemovePaletteAnimation(PANIM_106);
    STAGE.activePanims ^= PANIMS_TILESET0_1;
  }

  if ((TILESET_ID(0) == ST_BASE) && (TILESET_IDX(0) == 4)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_4) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_4;
      StartPaletteAnimation(PANIM_104, 0);
    }
    StepPaletteAnimation(PANIM_104);

  } else if (STAGE.activePanims & PANIMS_TILESET0_4) {
    RemovePaletteAnimation(PANIM_104);
    STAGE.activePanims ^= PANIMS_TILESET0_4;
  }

  if (STAGE.weather == SNOWY) {
    STAGE.snowTimer++;

    if (((c->y < PIXEL(800)) && (PIXEL(480) <= c->x)) && (c->x <= PIXEL(2160))) {
      if ((STAGE.snowTimer & 0xF) == 0) {
        Coords32 c;
        c.x = PIXEL(RANDOM(gRng) % 960) + PIXEL(1200);
        c.y = PIXEL(160);
        CreateSnow(&c, 896);
      }

    } else if (c->y < PIXEL(1120)) {
      if ((STAGE.snowTimer & 0x3F) == 0) {
        Coords32 c;
        c.x = PIXEL(RANDOM(gRng) % 240) + PIXEL(720);
        c.y = PIXEL(800);
        CreateSnow(&c, 320);
      }

    } else if ((STAGE.snowTimer & 0x1F) == 0) {
      Coords32 c;
      c.x = PIXEL(RANDOM(gRng) % 480) + PIXEL(2160);
      c.y = PIXEL(1280);
      CreateSnow(&c, 320);
    }
  }
}

static void ResistanceBase_Draw(Coords32* _) { return; }

static void ResistanceBase_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_104);
  RemovePaletteAnimation(PANIM_106);
}

// 司令室のパレットアニメを動かし, 転送の演出 (TRANSFER_STEP) に合わせて転送装置の光のアニメを流す
static void ResistanceBase_Layer2Update(MapLayer* l, const MapDef* _) {
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
      gWorld.state[1] = 0;
      gBlendRegBuffer.bldcnt = BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL;
      StartPaletteAnimation(PANIM_107, 0);
      StartPaletteAnimation(PANIM_108, 0);
      StartPaletteAnimation(PANIM_109, 0);
      StartPaletteAnimation(PANIM_110, 0);
      StartPaletteAnimation(PANIM_111, 0);
      StartPaletteAnimation(PANIM_112, 0);
      StartPaletteAnimation(PANIM_116, 0);
      StartPaletteAnimation(PANIM_117, 0);
      StartPaletteAnimation(PANIM_118, 0);
      l->unk_10 = 0;
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (TRANSFER_STEP == 0) {
        break;
      }
      StartPaletteAnimation(PANIM_114, 0);
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      if (((u8)StepPaletteAnimation(PANIM_114) != ANIM_NEXT_GOTO) || (TRANSFER_STEP != 2)) {
        break;
      }
      RemovePaletteAnimation(PANIM_114);
      StartPaletteAnimation(PANIM_115, 0);
      l->phase++;
      FALLTHROUGH;
    }
    case 3: {
      if ((u8)StepPaletteAnimation(PANIM_115) != ANIM_END) {
        break;
      }
      RemovePaletteAnimation(PANIM_115);
      l->unk_12 = 120;
      l->phase++;
      break;
    }
    case 4: {
      if (--l->unk_12 == 0) {
        TRANSFER_STEP = 0;
        l->phase = 1;
      }
      break;
    }
  }

  l->unk_10++;
  StepPaletteAnimation(PANIM_107);
  StepPaletteAnimation(PANIM_108);
  StepPaletteAnimation(PANIM_109);
  StepPaletteAnimation(PANIM_110);
  StepPaletteAnimation(PANIM_111);
  StepPaletteAnimation(PANIM_112);
  StepPaletteAnimation(PANIM_116);
  StepPaletteAnimation(PANIM_117);
  StepPaletteAnimation(PANIM_118);
}

static void ResistanceBase_Layer2Draw(MapLayer* l, const MapDef* mapDef) {
  LOAD_ANIM_TILES(ANIM_CMD_TELEPORTER_EMISSION, (l->unk_10 >> 2) & 7);
  MapLayer_DrawGeneral(l, mapDef);
}

static void ResistanceBase_Layer2Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  RemovePaletteAnimation(PANIM_107);
  RemovePaletteAnimation(PANIM_108);
  RemovePaletteAnimation(PANIM_109);
  RemovePaletteAnimation(PANIM_110);
  RemovePaletteAnimation(PANIM_111);
  RemovePaletteAnimation(PANIM_112);
  RemovePaletteAnimation(PANIM_116);
  RemovePaletteAnimation(PANIM_117);
  RemovePaletteAnimation(PANIM_118);
  RemovePaletteAnimation(PANIM_114);
  RemovePaletteAnimation(PANIM_115);
}

static void ResistanceBase_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    l->phase++;
  }
}

static void ResistanceBase_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    (l->prevViewportLeftTopPixel).y = 0;
    (l->prevViewportLeftTopPixel).x = 0;
    (l->scrollRate).x = 0x80;
    (l->scrollRate).y = 0x80;
    if ((l->viewportLeftTopPixel).x < 1440) {
      (l->scrollOffset).x = 360;
      (l->scrollOffset).y = 400;
    } else {
      (l->scrollOffset).x = 1200;
      (l->scrollOffset).y = 640;
    }
    l->phase++;
  }
}

static void ResistanceBase_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    (l->prevViewportLeftTopPixel).y = 0;
    (l->prevViewportLeftTopPixel).x = 0;
    (l->scrollRate).x = 0x20;
    (l->scrollRate).y = 0x20;
    if ((l->viewportLeftTopPixel).x < 1440) {
      (l->scrollOffset).x = 630;
      (l->scrollOffset).y = 700;
      gWorld.range.left = PIXEL(832);
      gWorld.range.right = MAX_X;
    } else {
      (l->scrollOffset).x = 2100;
      (l->scrollOffset).y = 1120;
      gWorld.range.left = 0;
      gWorld.range.right = PIXEL(2528);
    }

    if (STAGE.weather == SUNNY) {
      StartPaletteAnimation(PANIM_105, 0);
    } else if (STAGE.weather == NIGHT) {
      (l->scrollOffset).y -= 320;
      StartPaletteAnimation(PANIM_120, 0);
      StartPaletteAnimation(PANIM_121, 0);
      StartPaletteAnimation(PANIM_122, 0);
    } else if (STAGE.weather == SNOWY) {
      StartPaletteAnimation(PANIM_201, 0);
      StartPaletteAnimation(PANIM_202, 0);
    }

    l->unk_10 = 0;
    l->phase++;
  }

  if (STAGE.weather == SUNNY) {
    StepPaletteAnimation(PANIM_105);

  } else if (STAGE.weather == NIGHT) {
    StepPaletteAnimation(PANIM_120);
    StepPaletteAnimation(PANIM_121);
    StepPaletteAnimation(PANIM_122);
    StepPaletteAnimation(PANIM_123);
    l->unk_10++;
    if (l->unk_10 == 3600) {
      RemovePaletteAnimation(PANIM_123);
      StartPaletteAnimation(PANIM_123, 0);
      l->unk_10 = 0;
    }

  } else if (STAGE.weather == SNOWY) {
    StepPaletteAnimation(PANIM_201);
    StepPaletteAnimation(PANIM_202);
  }
}

static void ResistanceBase_Layer5Exit(MapLayer* l, const MapDef* _) {
  gWorld.range.left = 0;
  gWorld.range.top = 0;
  gWorld.range.right = MAX_X;
  gWorld.range.bottom = MAX_Y;
  RemovePaletteAnimation(PANIM_105);
  RemovePaletteAnimation(PANIM_120);
  RemovePaletteAnimation(PANIM_121);
  RemovePaletteAnimation(PANIM_122);
  RemovePaletteAnimation(PANIM_123);
  RemovePaletteAnimation(PANIM_201);
  RemovePaletteAnimation(PANIM_202);
}

static void ResistanceBase_Layer6Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
    l->phase++;
  }
}

static void ResistanceBase_Layer7Update(MapLayer* l, const MapDef* _) {
  bool32 b = FALSE;
  if (l->phase == 0) {
    (l->work).resistanceBase.wasAbove = 2;
    l->phase++;
  }

  if ((l->viewportLeftTopPixel).x > 1392 && (l->viewportLeftTopPixel).x < (1392 + DISPLAY_WIDTH)) {
    b = (l->viewportLeftTopPixel).y < 560;
    if (b != (l->work).resistanceBase.wasAbove) {
      if (b) {
        LoadChunk(5, 2, 21);
        LoadChunk(5, 3, 22);
        LoadChunk(5, 4, 82);
        LoadChunk(8, 2, 23);
        LoadChunk(8, 3, 24);
        LoadChunk(8, 4, 83);
      } else {
        LoadChunk(5, 2, 17);
        LoadChunk(5, 3, 33);
        LoadChunk(5, 4, 49);
        LoadChunk(8, 2, 20);
        LoadChunk(8, 3, 36);
        LoadChunk(8, 4, 52);
      }
      (l->work).resistanceBase.wasAbove = b;
    }
  }
}

// 天気に合わせて空の BG マップとパレットアニメを用意し, 雲を流す時間を進める
static void ResistanceBase_Layer8Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    if (STAGE.weather != NIGHT) {
      SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256;
      CpuFastCopy(BGMAP(BG_RESISTANCE_BASE_58), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
      CpuFastCopy(BGMAP(BG_RESISTANCE_BASE_59), SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
      if (STAGE.weather == SNOWY) {
        StartPaletteAnimation(PANIM_199, 0);
        StartPaletteAnimation(PANIM_200, 0);
      } else if (STAGE.weather == SUNSET) {
        StartPaletteAnimation(PANIM_274, 0);
        StartPaletteAnimation(PANIM_275, 0);
      }
    } else {
      SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
      CpuFastCopy(BGMAP(BG_RESISTANCE_BASE_60), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
      StartPaletteAnimation(PANIM_119, 0);
    }
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    (l->work).resistanceBaseSky.cloudTimer = 0;
    l->phase++;
  }

  if (STAGE.weather == SNOWY) {
    StepPaletteAnimation(PANIM_199);
    StepPaletteAnimation(PANIM_200);
  } else if (STAGE.weather == SUNSET) {
    StepPaletteAnimation(PANIM_274);
    StepPaletteAnimation(PANIM_275);
  }
  (l->work).resistanceBaseSky.cloudTimer++;
}

// 屋上の空 (BG3) を走査線ごとにずらし, 夜以外は雲を高さの帯ごとに違う速さで流す (ラスタースクロール)
static void ResistanceBase_Layer8Draw(MapLayer* l, const MapDef* _) {
  u16 x = (l->viewportLeftTopPixel).x;
  u16 y = (l->viewportLeftTopPixel).y - 160;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

    if (STAGE.weather != NIGHT) {
      u16 cx = (x * 44) / 100;
      u16 cy = (y * 44) / 100;
      for (i = 0; i < 72 - cy; i++) {
        buf[i] = (cy << 16) | ((cx + ((l->work).resistanceBaseSky.cloudTimer >> 1)) & 0xFFFF);
      }
      for (; i < 104 - cy; i++) {
        buf[i] = (cy << 16) | ((cx + ((l->work).resistanceBaseSky.cloudTimer >> 2)) & 0xFFFF);
      }
      for (; i < 128 - cy; i++) {
        buf[i] = (cy << 16) | ((cx + ((l->work).resistanceBaseSky.cloudTimer >> 3)) & 0xFFFF);
      }
      for (; i < 160 - cy; i++) {
        buf[i] = (cy << 16) | ((cx + ((l->work).resistanceBaseSky.cloudTimer >> 4)) & 0xFFFF);
      }
      for (; (i < DISPLAY_HEIGHT) && (y + i < 352); i++) {
        buf[i] = (160 - i) << 16;
      }
      for (; i < DISPLAY_HEIGHT; i++) {
        buf[i] = ((y + 64) << 16) | ((u32)(x * 3) >> 2);
      }
    } else {
      u16 sy = (y * 33) / 100 + 40;
      for (i = 0; i < 160 - sy; i++) {
        buf[i] = sy << 16;
      }
      for (; (i < DISPLAY_HEIGHT) && (y + i < 360); i++) {
        buf[i] = (168 - i) << 16;
      }
      for (; i < DISPLAY_HEIGHT; i++) {
        buf[i] = ((y + 64) << 16) | ((u32)(x * 3) >> 2);
      }
      StepPaletteAnimation(PANIM_119);
    }
  }
}

static void ResistanceBase_Layer8Exit(MapLayer* l, const MapDef* _) {
  RemovePaletteAnimation(PANIM_119);
  RemovePaletteAnimation(PANIM_199);
  RemovePaletteAnimation(PANIM_200);
  RemovePaletteAnimation(PANIM_274);
  RemovePaletteAnimation(PANIM_275);
}

static void ResistanceBase_Layer9Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(8, 8);
    l->phase++;
  }
}

static void ResistanceBase_Layer9Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  return;
}

static void ResistanceBase_Layer10Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    SHADOW_BGCNT(l->bg >> 4) = (SHADOW_BGCNT(l->bg >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
    l->phase++;
  }
}

static const MapLayerRoutine sResistanceBaseLayerRoutine[11] = {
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
             [LAYER_UPDATE] = ResistanceBase_Layer2Update,
             [LAYER_DRAW] = ResistanceBase_Layer2Draw,
             [LAYER_EXIT] = ResistanceBase_Layer2Exit,
             },
    [3] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer4Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer5Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = ResistanceBase_Layer5Exit,
             },
    [6] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer6Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [7] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer7Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [8] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer8Update,
             [LAYER_DRAW] = ResistanceBase_Layer8Draw,
             [LAYER_EXIT] = ResistanceBase_Layer8Exit,
             },
    [9] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer9Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = ResistanceBase_Layer9Exit,
             },
    [10] =
        {
             [LAYER_UPDATE] = ResistanceBase_Layer10Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"
