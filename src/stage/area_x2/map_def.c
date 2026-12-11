#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/bg.h"
#include "intr.h"
#include "memory.h"
#include "palette_animation.h"
#include "world.h"

#define STAGE (gWorld.work.areaX2)

// AreaX2State.activePanims, 動かしているパレットアニメの組
enum AreaX2Panims {
  PANIMS_TILESET1_1 = 1 << 0,  // tilesets[1] が 1 番のとき, PANIM_32, 33, 38..40, 142
  PANIMS_TILESET1_2 = 1 << 1,  // tilesets[1] が 2 番のとき, PANIM_147
  PANIMS_TILESET1_3 = 1 << 2,  // tilesets[1] が 3 番のとき, PANIM_145, 146
};

static void AreaX2_Init(Coords32*);
static void AreaX2_Update(Coords32*);
static void AreaX2_Draw(Coords32*);
static void AreaX2_Exit(Coords32*);

static const MapFunc sAreaX2MapRoutine[4] = {
    AreaX2_Init,
    AreaX2_Update,
    AreaX2_Draw,
    AreaX2_Exit,
};

static void AreaX2_Init(Coords32* _) {
  STAGE.unk_008 = 0;
  STAGE.activePanims = 0;
  STAGE.blendTimer = 0;
  gWorld.state[0] = 0;
  STAGE.layerSignals[0] = 0;
  STAGE.layerSignals[1] = 0;
  StartPaletteAnimation(PANIM_34, 0);
  StartPaletteAnimation(PANIM_35, 0);
  StartPaletteAnimation(PANIM_36, 0);
  StartPaletteAnimation(PANIM_37, 0);
  StartPaletteAnimation(PANIM_143, 0);
  StartPaletteAnimation(PANIM_144, 0);
}

static void AreaX2_Update(Coords32* _) {
  STAGE.unk_008++;
  STAGE.blendTimer++;

  if ((TILESET_ID(1) == ST_AREA_X2) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_32, 0);
      StartPaletteAnimation(PANIM_33, 0);
      StartPaletteAnimation(PANIM_38, 0);
      StartPaletteAnimation(PANIM_39, 0);
      StartPaletteAnimation(PANIM_40, 0);
      StartPaletteAnimation(PANIM_142, 0);
    }
    StepPaletteAnimation(PANIM_32);
    StepPaletteAnimation(PANIM_33);
    StepPaletteAnimation(PANIM_38);
    StepPaletteAnimation(PANIM_39);
    StepPaletteAnimation(PANIM_40);
    StepPaletteAnimation(PANIM_142);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_1)) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_32);
    RemovePaletteAnimation(PANIM_33);
    RemovePaletteAnimation(PANIM_38);
    RemovePaletteAnimation(PANIM_39);
    RemovePaletteAnimation(PANIM_40);
    RemovePaletteAnimation(PANIM_142);
  }

  if ((TILESET_ID(1) == ST_AREA_X2) && (TILESET_IDX(1) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_2;
      StartPaletteAnimation(PANIM_147, 0);
    }
    StepPaletteAnimation(PANIM_147);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_2)) {
    STAGE.activePanims ^= PANIMS_TILESET1_2;
    RemovePaletteAnimation(PANIM_147);
  }

  if ((TILESET_ID(1) == ST_AREA_X2) && (TILESET_IDX(1) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_3;
      StartPaletteAnimation(PANIM_145, 0);
      StartPaletteAnimation(PANIM_146, 0);
    }
    StepPaletteAnimation(PANIM_145);
    StepPaletteAnimation(PANIM_146);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_3)) {
    STAGE.activePanims ^= PANIMS_TILESET1_3;
    RemovePaletteAnimation(PANIM_145);
    RemovePaletteAnimation(PANIM_146);
  }

  StepPaletteAnimation(PANIM_34);
  StepPaletteAnimation(PANIM_35);
  StepPaletteAnimation(PANIM_36);
  StepPaletteAnimation(PANIM_37);
  StepPaletteAnimation(PANIM_143);
  StepPaletteAnimation(PANIM_144);
}

static void AreaX2_Draw(Coords32* _) {
  // Nop
  return;
}

static void AreaX2_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_32);
  RemovePaletteAnimation(PANIM_33);
  RemovePaletteAnimation(PANIM_34);
  RemovePaletteAnimation(PANIM_35);
  RemovePaletteAnimation(PANIM_36);
  RemovePaletteAnimation(PANIM_37);
  RemovePaletteAnimation(PANIM_38);
  RemovePaletteAnimation(PANIM_39);
  RemovePaletteAnimation(PANIM_40);
  RemovePaletteAnimation(PANIM_142);
  RemovePaletteAnimation(PANIM_143);
  RemovePaletteAnimation(PANIM_144);
  RemovePaletteAnimation(PANIM_145);
  RemovePaletteAnimation(PANIM_146);
  RemovePaletteAnimation(PANIM_147);
}

static void AreaX2_Layer2Update(MapLayer*, const MapDef*);
static void AreaX2_Layer2Draw(MapLayer*, const MapDef*);
static void AreaX2_Layer2Exit(MapLayer*, const MapDef*);
static void AreaX2_Layer3Update(MapLayer*, const MapDef*);
static void AreaX2_Layer3Draw(MapLayer*, const MapDef*);
static void AreaX2_Layer4Update(MapLayer*, const MapDef*);
static void AreaX2_Layer5Update(MapLayer*, const MapDef*);
static void AreaX2_Layer6Update(MapLayer*, const MapDef*);
static void AreaX2_Layer6Exit(MapLayer*, const MapDef*);

static const MapLayerRoutine sAreaX2LayerRoutine[7] = {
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
             [LAYER_UPDATE] = AreaX2_Layer2Update,
             [LAYER_DRAW] = AreaX2_Layer2Draw,
             [LAYER_EXIT] = AreaX2_Layer2Exit,
             },
    [3] =
        {
             [LAYER_UPDATE] = AreaX2_Layer3Update,
             [LAYER_DRAW] = AreaX2_Layer3Draw,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = AreaX2_Layer4Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = AreaX2_Layer5Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = AreaX2_Layer6Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = AreaX2_Layer6Exit,
             },
};

static void AreaX2_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD;
    l->phase++;
  }
}

// 0x08011820
// blendTimer に合わせて BG の半透明の濃さを 256 フレーム周期で上げ下げする
static void AreaX2_Layer2Draw(MapLayer* l, const MapDef* mapDef) {
  u16 eva = STAGE.blendTimer & 0xFF;
  if (eva < 64) {
    eva = 0;
  } else if (eva < 128) {
    eva = (eva - 64) >> 2;
  } else if (eva < 192) {
    eva = 16;
  } else {
    eva = 16 - ((eva - 192) >> 2);
  }
  gBlendRegBuffer.bldalpha = (eva & 0x1F) | ((16 - eva) << 8);
  MapLayer_DrawGeneral(l, mapDef);
}

static void AreaX2_Layer2Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  return;
}

static void AreaX2_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_AREA_X2_66), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->unk_10 = 0;
    l->phase++;
  }
  l->unk_10++;
}

// BG3 を走査線ごとにずらし, 帯ごとに違う速さで流れる遠景を作る (ラスタースクロール)
static void AreaX2_Layer3Draw(MapLayer* l, const MapDef* _) {
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i, slope;
    u16 x;
    s16 prev, cur;

    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

    x = ((l->viewportLeftTopPixel).x + l->unk_10) >> 3;
    prev = ((l->viewportLeftTopPixel).y - 1360) >> 2;
    cur = ((l->viewportLeftTopPixel).y - 1040) / 7;
    slope = (((cur - prev) + 148) << 8) / 148 - 256;
    for (i = DISPLAY_HEIGHT - 1; (i >= 0) && (cur + i > 135); i--) {
      buf[i] = ((cur - Q8_MUL_FLOOR(cur + i - 136, slope)) << 16) | x;
    }

    x = ((l->viewportLeftTopPixel).x + l->unk_10) >> 4;
    prev = cur;
    cur = ((l->viewportLeftTopPixel).y - 960) >> 3;
    slope = (((cur - prev) + 24) << 8) / 24 - 256;
    for (; (i >= 0) && (i + cur > 117); i--) {
      buf[i] = ((cur - Q8_MUL_FLOOR(i + cur - 118, slope)) << 16) | x;
    }

    x = ((l->viewportLeftTopPixel).x + l->unk_10) >> 5;
    prev = cur;
    for (; (i >= 0) && (i + prev > 111); i--) {
      buf[i] = (prev << 16) | x;
    }

    x = ((l->viewportLeftTopPixel).x - 3840) >> 3;
    for (; i >= 0; i--) {
      buf[i] = (prev << 16) | x;
    }
  }
}

static void AreaX2_Layer4Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(n >> 4) &= 0xFFFC;
      SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(3);
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (gWorld.state[0] == 3) {
        LoadChunk(17, 1, 60);
        LoadChunk(18, 1, 61);
        LoadChunk(17, 2, 76);
        LoadChunk(18, 2, 77);
        l->phase = 4;
        break;
      }
      if (gWorld.state[0] == 0) {
        break;
      }

      STAGE.layerSignals[0] = 1;
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      if (STAGE.layerSignals[0] == 0) {
        LoadChunk(17, 1, 60);
        LoadChunk(18, 1, 61);
        LoadChunk(17, 2, 76);
        LoadChunk(18, 2, 77);
        STAGE.layerSignals[0] = 1;
        l->phase++;
      }
      break;
    }
    case 3: {
      if (gWorld.state[0] == 2) {
        STAGE.layerSignals[1] = 1;
        l->phase++;
      }
      break;
    }
  }
}

static void AreaX2_Layer5Update(MapLayer* l, const MapDef* _) {
  switch (l->phase) {
    case 0: {
      if (gWorld.state[0] == 3) {
        (l->scrollOffset).y = -180;
        l->phase = 2;
        return;
      }
      if (STAGE.layerSignals[1] == 0) {
        return;
      }
      PlaySound(SE_UNK_e0);
      l->unk_10 = 0;
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      l->unk_10++;
      (l->scrollOffset).y = -l->unk_10;
      if (l->unk_10 >= 180) {
        StopSound(SE_UNK_e0);
        l->phase++;
      }
      break;
    }
  }
}

// レイヤ 4 の合図を受けて, この BG を 64 フレームかけてフェードインさせる
static void AreaX2_Layer6Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(n >> 4) &= 0xFFFC;
      SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(2);
      gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, 16);
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (gWorld.state[0] == 3) {
        (l->scrollRate).x = 0;
        (l->scrollRate).y = 0;
        (l->scrollOffset).x = 240;
        gBlendRegBuffer.bldcnt = 0;
        SHADOW_BGCNT(n >> 4) &= 0xFFFC;
        SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(3);
        l->phase = 5;
        break;
      }
      if (STAGE.layerSignals[0] == 0) {
        break;
      }
      l->unk_10 = 0;
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      l->unk_10++;
      gBlendRegBuffer.bldalpha = ((l->unk_10 >> 2) & 0x1F) | ((16 - (l->unk_10 >> 2)) << 8);
      if (l->unk_10 >= 64) {
        STAGE.layerSignals[0] = 0;
        l->phase++;
      }
      break;
    }
    case 3: {
      if (STAGE.layerSignals[0] != 0) {
        gBlendRegBuffer.bldcnt = 0;
        SHADOW_BGCNT(n >> 4) &= 0xFFFC;
        SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(3);
        l->phase++;
      }
      break;
    }
    case 4: {
      (l->scrollRate).x = 0;
      (l->scrollRate).y = 0;
      (l->scrollOffset).x = 240;
      l->phase++;
      break;
    }
  }
}

static void AreaX2_Layer6Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  return;
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"
