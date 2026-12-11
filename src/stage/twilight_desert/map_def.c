#include "bg.h"
#include "blend.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "intr.h"
#include "memory.h"
#include "palette_animation.h"
#include "progress.h"
#include "stage/twilight_desert.h"
#include "stagerun.h"
#include "window.h"
#include "world.h"

#define STAGE (gWorld.work.desert)

static void TwilightDesert_Init(Coords32*);
static void TwilightDesert_Update(Coords32*);
static void TwilightDesert_Draw(Coords32*);
static void TwilightDesert_Exit(Coords32*);

static const MapFunc sTwilightDesertMapRoutine[4] = {
    TwilightDesert_Init,
    TwilightDesert_Update,
    TwilightDesert_Draw,
    TwilightDesert_Exit,
};

static void TwilightDesert_Init(Coords32* _) {
  STAGE.carrybeeCount = 0;
  STAGE.sandShifting = 0;
  StartPaletteAnimation(PANIM_131, 0);
  StartPaletteAnimation(PANIM_132, 0);
}

static void TwilightDesert_Update(Coords32* c) {
  if (STAGE.carrybeeCount != 0) {
    if (!FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED) && !isSoundPlaying(SE_UNK_102)) {
      PlaySound(SE_UNK_102);
    }
    if ((STAGE.carrybeeCount != 0) && !FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED)) {
      goto _SKIP;
    }
  }
  if (isSoundPlaying(SE_UNK_102)) StopSound(SE_UNK_102);

_SKIP:
  if (c->x <= PIXEL(8160)) {
    if (((c->x >= PIXEL(1952)) && (c->x <= PIXEL(3920))) || ((c->x >= PIXEL(4080)) && (c->x <= PIXEL(4832))) || ((c->x >= PIXEL(6224)) && (c->x <= PIXEL(6960)))) {
      if (!isSoundPlaying(SE_UNK_c6)) PlaySound(SE_UNK_c6);
      SetStageNoiseVolume(SE_UNK_c6);
    } else {
      if (isSoundPlaying(SE_UNK_c6)) StopSound(SE_UNK_c6);
    }
  }
  StepPaletteAnimation(PANIM_131);
  StepPaletteAnimation(PANIM_132);
}

static void TwilightDesert_Draw(Coords32* _) {}

static void TwilightDesert_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_131);
  RemovePaletteAnimation(PANIM_132);
}

static void TwilightDesert_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_MOSAIC | BGCNT_CHARBASE(1));
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_TWILIGHT_DESERT_61), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->phase++;
  }
}

// 遠景 (BG3) を走査線ごとにずらし, 下の帯ほど速く横に流す (ラスタースクロール)
static void TwilightDesert_Layer2Draw(MapLayer* l, const MapDef* _) {
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    u16 x;
    s8 y;

    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

    x = (l->viewportLeftTopPixel).x >> 4;
    y = (((l->viewportLeftTopPixel).y + 160) >> 4) + 16;
    for (i = 0; (i < DISPLAY_HEIGHT) && (y + i < 137); i++) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 3;
    y = (((l->viewportLeftTopPixel).y - 160) >> 3) + 16;
    for (; (i < DISPLAY_HEIGHT) && (y + i < 137); i++) {
      buf[i] = (137 - i) << 16;
    }
    for (; (i < DISPLAY_HEIGHT) && (y + i < 154); i++) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 2;
    y = (((l->viewportLeftTopPixel).y - 320) >> 2) + 16;
    for (; (i < DISPLAY_HEIGHT) && (y + i < 153); i++) {
      buf[i] = (153 - i) << 16;
    }
    for (; i < DISPLAY_HEIGHT; i++) {
      buf[i] = (y << 16) | x;
    }
  }
}

// アヌビスが変える砂の地形 (sandShape) に合わせて, 画面を 2 回光らせてから地形のチャンクを差し替える
static void TwilightDesert_Layer3Update(MapLayer* l, const MapDef* _) {
  switch (l->phase) {
    case 0: {
      STAGE.sandShape = 0;
      STAGE.sandShifting = FALSE;
      STAGE.sandLevel = 0;
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, 16);
      l->unk_10 = 0;
      l->phase = 2;
      break;
    }
    case 1: {
      LoadChunk(36, 3, 38);
      STAGE.sandLevel = 0;
      l->unk_10 = 0;
      l->unk_12 = 0;
      FALLTHROUGH;
    }
    case 2: {
      if (STAGE.sandShape == 1) {
        l->phase = (l->phase == 1) ? 7 : 3;
      } else if (STAGE.sandShape == 2) {
        l->phase = (l->phase == 1) ? 18 : 14;
      } else if (STAGE.sandShape == 3) {
        l->phase = (l->phase == 1) ? 29 : 25;
      } else {
        l->phase = 2;
        STAGE.sandShifting = FALSE;
      }
      break;
    }
    case 3:
    case 5:
    case 9:
    case 11:
    case 14:
    case 16:
    case 20:
    case 22:
    case 25:
    case 27:
    case 31:
    case 33: {
      l->unk_12++;
      gBlendRegBuffer.bldalpha = (l->unk_12 & 0x1F) | (16 << 8);
      if (l->unk_12 == 16) {
        l->phase++;
      }
      break;
    }
    case 4:
    case 6:
    case 10:
    case 12:
    case 15:
    case 17:
    case 21:
    case 23:
    case 26:
    case 28:
    case 32:
    case 34: {
      l->unk_12--;
      gBlendRegBuffer.bldalpha = (l->unk_12 & 0x1F) | (16 << 8);
      if (l->unk_12 == 0) {
        l->phase++;
      }
      break;
    }
    case 7: {
      LoadChunk(36, 3, (l->unk_10 >> 2) + 67);
      l->unk_10++;
      gStageRun.vm.magnitude = 0x8003;
      if (l->unk_10 == 20) {
        STAGE.sandLevel = 1;
        gStageRun.vm.magnitude = 0;
        l->phase++;
      }
      break;
    }
    case 8: {
      if (STAGE.sandShape != 1) {
        l->phase++;
      } else {
        STAGE.sandShifting = FALSE;
      }
      break;
    }
    case 13: {
      l->unk_10--;
      gStageRun.vm.magnitude = 0x8003;
      LoadChunk(36, 3, (l->unk_10 >> 2) + 67);
      if (l->unk_10 == 0) {
        gStageRun.vm.magnitude = 0;
        l->phase = 1;
      }
      break;
    }
    case 18: {
      LoadChunk(36, 3, (l->unk_10 >> 2) + 72);
      l->unk_10++;
      gStageRun.vm.magnitude = 0x8003;
      if (l->unk_10 == 16) {
        STAGE.sandLevel = 2;
        gStageRun.vm.magnitude = 0;
        l->phase++;
      }
      break;
    }
    case 19: {
      if (STAGE.sandShape != 2) {
        l->phase++;
      } else {
        STAGE.sandShifting = FALSE;
      }
      break;
    }
    case 24: {
      l->unk_10--;
      gStageRun.vm.magnitude = 0x8003;
      LoadChunk(36, 3, (l->unk_10 >> 2) + 72);
      if (l->unk_10 == 0) {
        gStageRun.vm.magnitude = 0;
        l->phase = 1;
      }
      break;
    }
    case 29: {
      STAGE.sandLevel = 3;
      l->unk_10++;
      gBlendRegBuffer.bldalpha = (l->unk_10 & 0x1F) | ((16 - l->unk_10) << 8);
      if (l->unk_10 == 16) {
        STAGE.sandLevel = 4;
        LoadChunk(36, 3, 76);
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(16, 0);
        l->phase++;
      }
      break;
    }
    case 30: {
      if (!isSoundPlaying(SE_UNK_c6)) PlaySound(SE_UNK_c6);
      SetStageNoiseVolume(SE_UNK_c6);
      if (STAGE.sandShape != 3) {
        l->phase++;
      } else {
        STAGE.sandShifting = FALSE;
      }
      break;
    }
    case 35: {
      if (!isSoundPlaying(SE_UNK_c6)) PlaySound(SE_UNK_c6);
      SetStageNoiseVolume(SE_UNK_c6);
      LoadChunk(36, 3, 38);
      l->phase++;
      FALLTHROUGH;
    }
    case 36: {
      if (!isSoundPlaying(SE_UNK_c6)) PlaySound(SE_UNK_c6);
      SetStageNoiseVolume(SE_UNK_c6);
      STAGE.sandLevel = 3;
      l->unk_10--;
      gBlendRegBuffer.bldalpha = (l->unk_10 & 0x1F) | ((16 - l->unk_10) << 8);
      if (l->unk_10 == 0) {
        StopSound(SE_UNK_c6);
        l->phase = 1;
      }
      break;
    }
  }
}

// 砂の BG を半透明で用意し, ウィンドウ 1 でその上端を切る
static void TwilightDesert_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_TWILIGHT_DESERT_62), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[1] = 0xFF;
    gWindowRegBuffer.winin[2] |= 0xC;
    gWindowRegBuffer.winin[2] &= ~0x2;
    gWindowRegBuffer.winH.half[1] = WIN_RANGE2(0, 255);
    SHADOW_BGVOFS(n >> 4) = -128;
    gWindowRegBuffer.winV.half[1] = WIN_RANGE2(128, 160);
    l->phase++;
  }
}

// 砂の地形 (sandLevel) に合わせて砂の BG の高さを決め, ウィンドウ 1 でその上端を切る
static void TwilightDesert_Layer4Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  s32 h = 32;
  s16 y = (l->viewportLeftTopPixel).y - 480;

  SHADOW_BGHOFS(n >> 4) = 0;
  SHADOW_BGVOFS(n >> 4) = y;
  SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
  if (STAGE.sandLevel == 0) {
    SHADOW_BGVOFS(n >> 4) -= 128;
  } else if (STAGE.sandLevel == 1) {
    SHADOW_BGVOFS(n >> 4) -= 64;
    h = 64;
  } else if (STAGE.sandLevel == 2) {
    SHADOW_BGVOFS(n >> 4) -= 32;
  } else if (STAGE.sandLevel == 4) {
    SHADOW_BGVOFS(n >> 4) += 32;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
  }

  // 条件式の中で代入する形でしか一致しない (分けると比較と窓の値で 1 回の符号拡張を使い回してしまう)
  if ((y = DISPLAY_HEIGHT - y - h) > DISPLAY_HEIGHT - 1) {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
  } else {
    gVideoRegBuffer.dispcnt |= (n << 8);
    gWindowRegBuffer.winV.half[1] = WIN_RANGE(y, DISPLAY_HEIGHT);
  }
}

static void TwilightDesert_Layer4Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt &= ~(DISPCNT_WIN1_ON);
  gWindowRegBuffer.winin[2] |= 0xE;
}

static void TwilightDesert_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    (l->scrollRate).x = 0xE0;
    (l->scrollOffset).x = 960;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(3);
    l->phase++;
  }
}

static void TwilightDesert_Layer2Draw(MapLayer*, const MapDef*);
static void TwilightDesert_Layer3Update(MapLayer*, const MapDef*);
static void TwilightDesert_Layer4Update(MapLayer*, const MapDef*);
static void TwilightDesert_Layer4Draw(MapLayer*, const MapDef*);

static const MapLayerRoutine sTwilightDesertLayerRoutine[6] = {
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
             [LAYER_UPDATE] = TwilightDesert_Layer2Update,
             [LAYER_DRAW] = TwilightDesert_Layer2Draw,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = TwilightDesert_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = TwilightDesert_Layer4Update,
             [LAYER_DRAW] = TwilightDesert_Layer4Draw,
             [LAYER_EXIT] = TwilightDesert_Layer4Exit,
             },
    [5] =
        {
             [LAYER_UPDATE] = TwilightDesert_Layer5Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

void TwilightDesert_ShiftSand(u8 val) {
  STAGE.sandShape = val;
  STAGE.sandShifting = 1;
}

u16 TwilightDesert_IsSandShifting(void) { return (u16)STAGE.sandShifting; }

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"
