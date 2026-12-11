#include "bg.h"
#include "gfx.h"
#include "global.h"
#include "graphics/tileset.h"
#include "palette_animation.h"
#include "quake.h"
#include "score.h"
#include "stage/repair_factory.h"
#include "world.h"

#define STAGE (gWorld.work.repairFactory)

#define CONVEYOR_SPEED PIXEL(1.333)

static void RepairFactory_Init(Coords32*);
static void RepairFactory_Update(Coords32*);
static void RepairFactory_Draw(Coords32*);
static void RepairFactory_Exit(Coords32*);

static const MapFunc sRepairFactoryMapRoutine[4] = {
    RepairFactory_Init,
    RepairFactory_Update,
    RepairFactory_Draw,
    RepairFactory_Exit,
};

static void RepairFactory_Init(Coords32* _) {
  gWorld.state[0] = 0;
  STAGE.unk_000 = 0;
  STAGE.unk_001 = 0;
  STAGE.unk_002 = 0;
  StartPaletteAnimation(PANIM_43, 0);
  StartPaletteAnimation(PANIM_44, 0);
}

// 0x0800D6B4
static void RepairFactory_Update(Coords32* c) {
  if ((TILESET_ID(1) == ST_REPAIR_FACTORY) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.unk_000 & (1 << 0)) == 0) {
      STAGE.unk_000 |= (1 << 0);
      StartPaletteAnimation(PANIM_45, 0);
    }
    StepPaletteAnimation(PANIM_45);

  } else if (STAGE.unk_000 & (1 << 0)) {
    STAGE.unk_000 ^= (1 << 0);
    RemovePaletteAnimation(PANIM_45);
  }

  if ((TILESET_ID(1) == ST_REPAIR_FACTORY) && (TILESET_IDX(1) == 4)) {
    if ((STAGE.unk_000 & (1 << 1)) == 0) {
      STAGE.unk_000 |= (1 << 1);
      StartPaletteAnimation(PANIM_46, 0);
      StartPaletteAnimation(PANIM_47, 0);
      StartPaletteAnimation(PANIM_48, 0);
    }
    StepPaletteAnimation(PANIM_46);
    StepPaletteAnimation(PANIM_47);
    StepPaletteAnimation(PANIM_48);

  } else if (STAGE.unk_000 & (1 << 1)) {
    STAGE.unk_000 ^= (1 << 1);
    RemovePaletteAnimation(PANIM_46);
    RemovePaletteAnimation(PANIM_47);
    RemovePaletteAnimation(PANIM_48);
  }

  StepPaletteAnimation(PANIM_43);
  StepPaletteAnimation(PANIM_44);

  // Toggle Conveyor Direction
  if (gWorld.state[0] == 0) {
    gWorld.map.conveyor[0] = -CONVEYOR_SPEED;
    gWorld.map.conveyor[1] = CONVEYOR_SPEED;
    STAGE.unk_001++;
    if (STAGE.unk_001 == 6) STAGE.unk_001 = 0;
  } else {
    gWorld.map.conveyor[0] = CONVEYOR_SPEED;
    gWorld.map.conveyor[1] = -CONVEYOR_SPEED;
    STAGE.unk_001--;
    if (STAGE.unk_001 < 0) STAGE.unk_001 = 5;
  }

  STAGE.unk_002++;
  if (STAGE.unk_002 == 45) STAGE.unk_002 = 0;

  if ((c->x > PIXEL(4304) && c->x < PIXEL(5760)) || (c->x < PIXEL(480) && c->y < PIXEL(320))) {
    if (!isSoundPlaying(SE_UNK_10b)) PlaySound(SE_UNK_10b);
    SetStageNoiseVolume(SE_UNK_10b);
  } else {
    if (isSoundPlaying(SE_UNK_10b)) StopSound(SE_UNK_10b);
  }
}

static void RepairFactory_Draw(Coords32* _) {
  LOAD_ANIM_TILES(ANIM_REPAIR_FACTORY_CONVEYOR, (STAGE.unk_001 << 1) / 3);
  LOAD_ANIM_TILES(ANIM_IRON_SCRAP, STAGE.unk_002 / 9);
  if ((TILESET_ID(1) == ST_REPAIR_FACTORY) && (TILESET_IDX(1) == 4)) {
    if (gClearedMissions & (1 << ST_MISSILE_FACTORY)) LOAD_ANIM_TILES(ANIM_FACTORY92, 0);
  }
}

static void RepairFactory_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_43);
  RemovePaletteAnimation(PANIM_44);
  RemovePaletteAnimation(PANIM_45);
  RemovePaletteAnimation(PANIM_46);
  RemovePaletteAnimation(PANIM_47);
  RemovePaletteAnimation(PANIM_48);
  if (isSoundPlaying(SE_UNK_10b)) StopSound(SE_UNK_10b);
}

static void RepairFactory_Layer2Update(MapLayer*, const MapDef*);
static void RepairFactory_Layer3Update(MapLayer*, const MapDef*);

static const MapLayerRoutine sRepairFactoryLayerRoutine[4] = {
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
             [LAYER_UPDATE] = RepairFactory_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = RepairFactory_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

// 0x0800DA04
static void RepairFactory_Layer2Update(MapLayer* l, const MapDef* _) {
  s32 chunkX;

  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
    (l->scrollRate).x = 0xC0;
    (l->scrollRate).y = 0xC0;
    l->phase++;
  }

  chunkX = gChunkX[(l->viewportLeftTopPixel).x >> 4];
  if (chunkX < 6) {
    (l->scrollRate).y = 0x100;
    (l->scrollOffset).x = 120;
  } else if (chunkX < 17) {
    (l->scrollOffset).x = 960;
    (l->scrollOffset).y = 200;
  } else if (chunkX < 20) {
    (l->scrollOffset).x = 1080;
    (l->scrollOffset).y = 140;
  } else {
    (l->scrollOffset).x = 1752;
    (l->scrollOffset).y = 200;
  }
}

// 0x0800DA80
static void RepairFactory_Layer3Update(MapLayer* l, const MapDef* _) {
  s32 x = gChunkX[(l->viewportLeftTopPixel).x >> 4];
  if (x < 6) {
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x100;
    (l->scrollOffset).x = 360;
  } else if (x < 15) {
    (l->scrollOffset).x = 1560;
    (l->scrollOffset).y = 320;
  } else if (x < 17) {
    (l->scrollOffset).x = 1920;
    (l->scrollOffset).y = 400;
  } else if (x < 20) {
    (l->scrollOffset).x = 2160;
    (l->scrollOffset).y = 280;
  } else if (x < 28) {
    (l->scrollOffset).x = 3000;
    (l->scrollOffset).y = 400;
  } else {
    (l->scrollOffset).x = 3504;
    (l->scrollOffset).y = 400;
  }
}

// 0x0800DAEC
bool16 RepairFactory_BreakBlock(s32 x, s32 y) {
  if (x >= PIXEL(1680) && x < PIXEL(1680 + 480)) {
    if (y >= PIXEL(640) && y < PIXEL(960)) {
      World* w = &gWorld;
      if (GET_TILE(&w->map, x >> 12, y >> 12) != GET_TILE(&w->map, x >> 12, (y - PIXEL(640)) >> 12)) {
        Coords32 c = {x, y};
        if (x < PIXEL(1680 + 240)) {
          LoadChunk(7, 4, 54);
        } else {
          LoadChunk(8, 4, 55);
        }
        AppendQuake(8, &c);
        return TRUE;
      }
    }
  }
  return FALSE;
}

#undef STAGE

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"
