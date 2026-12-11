#include "camera.h"
#include "entity.h"
#include "global.h"
#include "palette_animation.h"
#include "progress.h"
#include "quake.h"
#include "stagerun.h"
#include "vm.h"
#include "world.h"

#define STAGE (gWorld.work.subArcadia)

// SubArcadiaState.activePanims, 動かしているパレットアニメの組
enum SubArcadiaPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_124, PANIM_125, PANIM_126, PANIM_130, PANIM_166
  PANIMS_TILESET1_1 = 1 << 1,  // tilesets[1] が 1 番のとき, PANIM_127, PANIM_128, PANIM_129
  PANIMS_TILESET0_2 = 1 << 2,  // tilesets[0] が 2 番のとき, PANIM_161, PANIM_162, PANIM_163, PANIM_164, PANIM_165
  PANIMS_TILESET1_3 = 1 << 3,  // tilesets[1] が 3 番のとき, PANIM_154 から PANIM_160
};

static void SubArcadia_Init(Coords32*);
static void SubArcadia_Update(Coords32*);
static void SubArcadia_Draw(Coords32*);
static void SubArcadia_Exit(Coords32*);

static const MapFunc sSubArcadiaMapRoutine[4] = {
    SubArcadia_Init,
    SubArcadia_Update,
    SubArcadia_Draw,
    SubArcadia_Exit,
};

static void SubArcadia_Init(Coords32* _) {
  STAGE.activePanims = 0;
  STAGE.cyberspaceEntered = 0;
}

static void SubArcadia_Update(Coords32* _) {
  if ((TILESET_ID(0) == ST_SUB_ARCADIA) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_124, 0);
      StartPaletteAnimation(PANIM_125, 0);
      StartPaletteAnimation(PANIM_126, 0);
      StartPaletteAnimation(PANIM_130, 0);
      StartPaletteAnimation(PANIM_166, 0);
    }
    StepPaletteAnimation(PANIM_124);
    StepPaletteAnimation(PANIM_125);
    StepPaletteAnimation(PANIM_126);
    StepPaletteAnimation(PANIM_130);
    StepPaletteAnimation(PANIM_166);

  } else if (STAGE.activePanims & PANIMS_TILESET0_0) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_124);
    RemovePaletteAnimation(PANIM_125);
    RemovePaletteAnimation(PANIM_126);
    RemovePaletteAnimation(PANIM_130);
    RemovePaletteAnimation(PANIM_166);
  }

  if ((TILESET_ID(1) == ST_SUB_ARCADIA) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_127, 0);
      StartPaletteAnimation(PANIM_128, 0);
      StartPaletteAnimation(PANIM_129, 0);
    }
    StepPaletteAnimation(PANIM_127);
    StepPaletteAnimation(PANIM_128);
    StepPaletteAnimation(PANIM_129);

  } else if (STAGE.activePanims & PANIMS_TILESET1_1) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_127);
    RemovePaletteAnimation(PANIM_128);
    RemovePaletteAnimation(PANIM_129);
  }

  if ((TILESET_ID(0) == ST_SUB_ARCADIA) && (TILESET_IDX(0) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_2;
      StartPaletteAnimation(PANIM_161, 0);
      StartPaletteAnimation(PANIM_162, 0);
      StartPaletteAnimation(PANIM_163, 0);
      StartPaletteAnimation(PANIM_164, 0);
      StartPaletteAnimation(PANIM_165, 0);
    }
    StepPaletteAnimation(PANIM_161);
    StepPaletteAnimation(PANIM_162);
    StepPaletteAnimation(PANIM_163);
    StepPaletteAnimation(PANIM_164);
    StepPaletteAnimation(PANIM_165);

  } else if (STAGE.activePanims & PANIMS_TILESET0_2) {
    STAGE.activePanims ^= PANIMS_TILESET0_2;
    RemovePaletteAnimation(PANIM_161);
    RemovePaletteAnimation(PANIM_162);
    RemovePaletteAnimation(PANIM_163);
    RemovePaletteAnimation(PANIM_164);
    RemovePaletteAnimation(PANIM_165);
  }

  if ((TILESET_ID(1) == ST_SUB_ARCADIA) && (TILESET_IDX(1) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_3;
      StartPaletteAnimation(PANIM_154, 0);
      StartPaletteAnimation(PANIM_155, 0);
      StartPaletteAnimation(PANIM_156, 0);
      StartPaletteAnimation(PANIM_157, 0);
      StartPaletteAnimation(PANIM_158, 0);
      StartPaletteAnimation(PANIM_159, 0);
      StartPaletteAnimation(PANIM_160, 0);
    }
    StepPaletteAnimation(PANIM_154);
    StepPaletteAnimation(PANIM_155);
    StepPaletteAnimation(PANIM_156);
    StepPaletteAnimation(PANIM_157);
    StepPaletteAnimation(PANIM_158);
    StepPaletteAnimation(PANIM_159);
    StepPaletteAnimation(PANIM_160);

  } else if (STAGE.activePanims & PANIMS_TILESET1_3) {
    STAGE.activePanims ^= PANIMS_TILESET1_3;
    RemovePaletteAnimation(PANIM_154);
    RemovePaletteAnimation(PANIM_155);
    RemovePaletteAnimation(PANIM_156);
    RemovePaletteAnimation(PANIM_157);
    RemovePaletteAnimation(PANIM_158);
    RemovePaletteAnimation(PANIM_159);
    RemovePaletteAnimation(PANIM_160);
  }

  if (STAGE.cyberspaceEntered == 0) {
    if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
      STAGE.cyberspaceEntered = 1;
      LoadChunk(1, 6, 78);
    }
    if (STAGE.cyberspaceEntered == 0) {
      return;
    }
  }

  if (!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
    STAGE.cyberspaceEntered = 1;
    LoadChunk(1, 6, 23);
  }
}

static void SubArcadia_Draw(Coords32* _) { return; }

static void SubArcadia_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_124);
  RemovePaletteAnimation(PANIM_125);
  RemovePaletteAnimation(PANIM_126);
  RemovePaletteAnimation(PANIM_127);
  RemovePaletteAnimation(PANIM_128);
  RemovePaletteAnimation(PANIM_129);
  RemovePaletteAnimation(PANIM_130);
  RemovePaletteAnimation(PANIM_154);
  RemovePaletteAnimation(PANIM_155);
  RemovePaletteAnimation(PANIM_156);
  RemovePaletteAnimation(PANIM_157);
  RemovePaletteAnimation(PANIM_158);
  RemovePaletteAnimation(PANIM_159);
  RemovePaletteAnimation(PANIM_160);
  RemovePaletteAnimation(PANIM_161);
  RemovePaletteAnimation(PANIM_162);
  RemovePaletteAnimation(PANIM_163);
  RemovePaletteAnimation(PANIM_164);
  RemovePaletteAnimation(PANIM_165);
  RemovePaletteAnimation(PANIM_166);
}

static void SubArcadia_Layer2Update(MapLayer*, const MapDef*);
static void SubArcadia_Layer3Update(MapLayer*, const MapDef*);

static const MapLayerRoutine sSubArcadiaLayerRoutine[4] = {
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
             [LAYER_UPDATE] = SubArcadia_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = SubArcadia_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

#undef STAGE

// 始めのカメラのいる区画に応じて, 遠景のスクロールの倍率と基準の位置を決める
static void SubArcadia_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    if ((l->viewportLeftTopPixel).x > 2160) {
      (l->scrollRate).x = 0x100;
      (l->scrollRate).y = 0x40;
      (l->scrollOffset).x = 0;
      (l->scrollOffset).y = 1800;
    } else if ((l->viewportLeftTopPixel).y < 480) {
      (l->scrollRate).x = 0x80;
      (l->scrollRate).y = 0x80;
      (l->scrollOffset).x = 120;
      (l->scrollOffset).y = 80;
    } else {
      (l->scrollRate).x = 0x40;
      (l->scrollRate).y = 0x40;
      (l->scrollOffset).x = 360;
      (l->scrollOffset).y = 720;
    }
    l->phase++;
  }
}

static void SubArcadia_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0x100;
    (l->scrollRate).y = 0x80;
    (l->scrollOffset).x = 0;
    (l->scrollOffset).y = 1200;
    l->phase++;
  }
}
