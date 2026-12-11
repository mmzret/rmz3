#include "bg.h"
#include "global.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette_animation.h"
#include "progress.h"
#include "quake.h"
#include "stage/giant_elevator.h"
#include "stagerun.h"
#include "world.h"

#define STAGE (gWorld.work.giantElevator)
#define ELEVATOR_STEP (gWorld.state[0])  // エレベーターの進み, 区間を進むごとに増える
#define BOSS_BATTLE (gWorld.state[1])    // ボス戦の前のカットシーンが終わるとスクリプト (SET_STAGE_STATE(1, 1)) が 1 にする, 縦穴の奥の背景 (レイヤ 7, 8) が流れ始める

// GiantElevatorState.activePanims, 動かしているパレットアニメの組
enum GiantElevatorPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_216
  PANIMS_TILESET1_1 = 1 << 1,  // tilesets[1] が 1 番のとき, PANIM_215
  PANIMS_TILESET1_2 = 1 << 2,  // tilesets[1] が 2 番のとき, PANIM_217
};

void GiantElevator_RemoveBreakableWall();

static void GiantElevator_Init(Coords32*);
static void GiantElevator_Update(Coords32*);
static void GiantElevator_Draw(Coords32*);
static void GiantElevator_Exit(Coords32*);

static const MapFunc sGiantElevatorMapRoutine[4] = {
    GiantElevator_Init,
    GiantElevator_Update,
    GiantElevator_Draw,
    GiantElevator_Exit,
};

static void GiantElevator_Init(Coords32* _) {
  ELEVATOR_STEP = 0;
  BOSS_BATTLE = 0;
  STAGE.activePanims = 0;
  STAGE.unk_004 = 0;
  STAGE.unk_006 = 0;
  if (FLAG(gRunProgress.progress.flags, FLAG_GIANT_ELEVATOR_WALL_BROKEN)) {
    GiantElevator_RemoveBreakableWall();
  }
}

static void GiantElevator_Update(Coords32* _) {
  if ((TILESET_ID(0) == ST_GIANT_ELEVATOR) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_216, 0);
    }
    StepPaletteAnimation(PANIM_216);

  } else if ((STAGE.activePanims & PANIMS_TILESET0_0)) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_216);
  }

  if ((TILESET_ID(1) == ST_GIANT_ELEVATOR) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_215, 0);
    }
    StepPaletteAnimation(PANIM_215);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_1)) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_215);
  }

  if ((TILESET_ID(1) == ST_GIANT_ELEVATOR) && (TILESET_IDX(1) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_2;
      StartPaletteAnimation(PANIM_217, 0);
      STAGE.unk_006 = 0;
    }
    StepPaletteAnimation(PANIM_217);
    if (ELEVATOR_STEP >= 11) {
      if (STAGE.unk_004 != 0) {
        STAGE.unk_004 -= 2;
      }
    } else if (ELEVATOR_STEP > 1) {
      if (STAGE.unk_004 < 256) {
        STAGE.unk_004 += 2;
      } else if (ELEVATOR_STEP == 2) {
        ELEVATOR_STEP++;
      }
    }
    STAGE.unk_006 += STAGE.unk_004;
    if (STAGE.unk_006 >= 2560) {
      STAGE.unk_006 = 0;
    }

  } else if ((STAGE.activePanims & PANIMS_TILESET1_2)) {
    STAGE.activePanims ^= PANIMS_TILESET1_2;
    RemovePaletteAnimation(PANIM_217);
  }
}

// 0x08014038
static void GiantElevator_Draw(Coords32* _) {
  if ((TILESET_ID(1) == ST_GIANT_ELEVATOR) && (TILESET_IDX(1) == 2)) {
    LOAD_ANIM_TILES(ANIM_GELEVATOR_PF, STAGE.unk_006 >> 9);
  }
}

static void GiantElevator_Exit(Coords32* _) {}

static void GiantElevator_Layer2Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer3Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer3Draw(MapLayer*, const MapDef*);
static void GiantElevator_Layer4Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer4Draw(MapLayer*, const MapDef*);
static void GiantElevator_Layer5Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer5Draw(MapLayer*, const MapDef*);
static void GiantElevator_Layer6Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer6Draw(MapLayer*, const MapDef*);
static void GiantElevator_Layer7Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer7Draw(MapLayer*, const MapDef*);
static void GiantElevator_Layer8Update(MapLayer*, const MapDef*);
static void GiantElevator_Layer8Draw(MapLayer*, const MapDef*);

static const MapLayerRoutine sGiantElevatorLayerRoutine[9] = {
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
             [LAYER_UPDATE] = GiantElevator_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = GiantElevator_Layer3Update,
             [LAYER_DRAW] = GiantElevator_Layer3Draw,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = GiantElevator_Layer4Update,
             [LAYER_DRAW] = GiantElevator_Layer4Draw,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = GiantElevator_Layer5Update,
             [LAYER_DRAW] = GiantElevator_Layer5Draw,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = GiantElevator_Layer6Update,
             [LAYER_DRAW] = GiantElevator_Layer6Draw,
             [LAYER_EXIT] = NULL,
             },
    [7] =
        {
             [LAYER_UPDATE] = GiantElevator_Layer7Update,
             [LAYER_DRAW] = GiantElevator_Layer7Draw,
             [LAYER_EXIT] = NULL,
             },
    [8] =
        {
             [LAYER_UPDATE] = GiantElevator_Layer8Update,
             [LAYER_DRAW] = GiantElevator_Layer8Draw,
             [LAYER_EXIT] = NULL,
             },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

static const TileShift sTileShift1 = {x : 247, y : 130, width : 8, height : 30};  // 0x083458B4
static const TileShift sTileShift2 = {x : 179, y : 114, width : 1, height : 4};   // 0x083458BC

// カメラのいる区間に応じて, 遠景のスクロールの倍率と基準の位置を切り替える
static void GiantElevator_Layer2Update(MapLayer* l, const MapDef* _) {
  if (((l->viewportLeftTopPixel).x < 2880) && ((l->viewportLeftTopPixel).y < 960)) {
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x40;
    (l->scrollOffset).x = 1260;
    (l->scrollOffset).y = 240;
  } else if ((l->viewportLeftTopPixel).x < 3840) {
    (l->scrollRate).x = 0x80;
    (l->scrollRate).y = 0x80;
    (l->scrollOffset).x = 1440;
    if ((l->viewportLeftTopPixel).y < 960) {
      (l->scrollOffset).y = 400;
    } else {
      (l->scrollOffset).y = 800;
    }
  } else {
    (l->scrollRate).x = 0x80;
    (l->scrollRate).y = 0x80;
    (l->scrollOffset).x = 2280;
    (l->scrollOffset).y = 1040;
  }
}

static void GiantElevator_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_98, 0, 0);
    l->unk_10 = 0;
    l->phase++;
  }
  if ((l->viewportLeftTopPixel).x < 848) {
    l->unk_10--;
  } else {
    l->unk_10++;
  }
}

static void GiantElevator_Layer3Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  s32 x = (l->viewportLeftTopPixel).x;
  if (x < 848) {
    SHADOW_BGHOFS(n >> 4) = (x - 240) >> 1;
  } else {
    SHADOW_BGHOFS(n >> 4) = (x - 1200) >> 1;
  }
  SHADOW_BGVOFS(n >> 4) = (l->viewportLeftTopPixel).y + (l->unk_10 >> 1);
}

static void GiantElevator_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_97, 0, 0);
    l->unk_10 = 0;
    l->phase++;
  }
  if ((l->viewportLeftTopPixel).x < 848) {
    l->unk_10++;
  } else {
    l->unk_10--;
  }
}

static void GiantElevator_Layer4Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  s32 x = (l->viewportLeftTopPixel).x;
  if (x < 848) {
    SHADOW_BGHOFS(n >> 4) = (x - 240) >> 2;
  } else {
    SHADOW_BGHOFS(n >> 4) = (x - 1200) >> 2;
  }
  SHADOW_BGVOFS(n >> 4) = (l->viewportLeftTopPixel).y + (l->unk_10 >> 2);
}

// エレベーターの進みに合わせて縦穴の背景 3 枚を流す速さを変え, 最後に手前の背景を横へ逃がす
static void GiantElevator_Layer5Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512);
      Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_96, 0, 0);
      Bg_LoadMapTo(SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, gBgMapOffsets, BG_GIANT_ELEVATOR_95, 0, 0);
      STAGE.nearPos.x = 0;
      STAGE.nearPos.y = 0;
      STAGE.nearShiftX = 0;
      STAGE.midPos.x = 0;
      STAGE.midPos.y = 0;
      STAGE.farPos.x = 0;
      STAGE.farPos.y = 0;
      STAGE.nearSpeed = 0;
      STAGE.midSpeed = 0;
      STAGE.farSpeed = 0;
      l->unk_10 = 0x80;
      l->unk_12 = 0;
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (ELEVATOR_STEP <= 2) {
        break;
      }
      PlaySound(SE_UNK_141);
      AppendQuake(4, &CAM->pos);
      l->phase++;
      FALLTHROUGH;
    }
    case 2:
    case 4:
    case 6:
    case 8: {
      if (STAGE.nearPos.y > 0x10000) {
        ELEVATOR_STEP++;
        l->phase++;
      }
      break;
    }
    case 3:
    case 5:
    case 7: {
      STAGE.nearPos.y = 0x10000;
      if (ELEVATOR_STEP & 1) {
        if (l->phase == 3) {
          StopSound(SE_UNK_141);
          PlaySound(SE_UNK_142);
          l->unk_10 = 0x200;
        } else {
          StopSound(SE_UNK_142);
          PlaySound(SE_UNK_141);
          l->unk_10 = 0x80;
        }
        STAGE.nearPos.y = -0x10000;
        l->phase++;
      }
      break;
    }
    case 9: {
      if (l->unk_12 < 64) {
        l->unk_12++;
      } else {
        s32 d = (0x1E000 - STAGE.nearShiftX) >> 5;
        if (d < STAGE.nearSpeed) {
          STAGE.nearSpeed = d;
        }
        if (d == 0) {
          ShiftTiles(247, 100, &sTileShift1);
          STAGE.nearShiftX = 0x1E000;
          StopSound(SE_UNK_141);
          StopSound(SE_UNK_142);
          PlaySound(SE_UNK_143);
          PlaySound(SE_UNK_144);
          AppendQuake(2, &CAM->pos);
          ELEVATOR_STEP++;
          l->phase++;
        }
      }
      STAGE.nearShiftX += Q8_MUL_FLOOR(SIN(l->unk_12), STAGE.nearSpeed);
      STAGE.nearPos.y += Q8_MUL_FLOOR(COS(l->unk_12), STAGE.nearSpeed);
      STAGE.nearPos.x = STAGE.nearShiftX + ((((l->viewportLeftTopPixel).x << 8) - 0xE6800) >> 2);
      break;
    }
    case 10: {
      STAGE.nearPos.x = STAGE.nearShiftX + ((((l->viewportLeftTopPixel).x << 8) - 0xE6800) >> 2);
      break;
    }
  }

  if (l->phase < 9) {
    s32 x;
    // x を先に別の文で求めると, 書き込み先のアドレスを作る順番が変わって一致しない
    STAGE.nearPos.x = (x = ((l->viewportLeftTopPixel).x << 8) - 0xE6800) >> 2;
    STAGE.midPos.x = (x * 3) >> 4;
    STAGE.farPos.x = x >> 3;
  }

  if ((l->phase >= 2) && (l->phase <= 8)) {
    if (STAGE.nearSpeed < l->unk_10 * 6) {
      STAGE.nearSpeed += 6;
    }
    if (STAGE.nearSpeed > l->unk_10 * 6) {
      STAGE.nearSpeed -= 6;
    }
    STAGE.nearPos.y += STAGE.nearSpeed;
    if (STAGE.midSpeed < l->unk_10 * 4) {
      STAGE.midSpeed += 4;
    }
    if (STAGE.midSpeed > l->unk_10 * 4) {
      STAGE.midSpeed -= 4;
    }
    STAGE.midPos.y += STAGE.midSpeed;
    if (STAGE.farSpeed < l->unk_10 * 3) {
      STAGE.farSpeed += 3;
    }
    if (STAGE.farSpeed > l->unk_10 * 3) {
      STAGE.farSpeed -= 3;
    }
    STAGE.farPos.y += STAGE.farSpeed;
  }
}

// BG2 に縦穴の中ほどと手前の背景を, 走査線ごとにスクロール値を切り替えて重ねて出す
static void GiantElevator_Layer5Draw(MapLayer* l, const MapDef* _) {
  u16 x0 = STAGE.nearPos.x >> 8;
  s16 y0 = STAGE.nearPos.y >> 8;
  u16 x1 = STAGE.midPos.x >> 8;
  u16 y1 = (STAGE.midPos.y >> 8) & 0x1FF;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    Intr_RequestRaster32(buf, REG_ADDR_BG2HOFS, 4);
    for (i = 0; i < DISPLAY_HEIGHT; i++) {
      if ((i + y1) & 256) {
        buf[i] = (y1 << 16) | x1;
      } else {
        buf[i] = ((y1 + 256) << 16) | x1;
      }
    }
    if ((y0 < 256) || (l->phase >= 8)) {
      for (i = 0; i < DISPLAY_HEIGHT; i++) {
        if (((i + y0) & 256) == 0) {
          buf[i] = (y0 << 16) | x0;
        } else if ((l->phase >= 8) && (y0 > 0)) {
          buf[i] = ((y0 + 256) << 16) | x0;
        }
      }
    }
  }
}

// エレベーターの進みが 10 になったら, このレイヤを地形と同じチャンクの描き方に切り替え, 以後は nearShiftX で横にずらす
static void GiantElevator_Layer6Update(MapLayer* l, const MapDef* mapDef) {
  const u16 n = l->bg;
  const StageTileData* set;
  Tile* tiles;
  Chunk* chunks;
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
      Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_94, 0, 0);
      l->unk_10 = 0;
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (ELEVATOR_STEP < 10) {
        break;
      }
      set = mapDef->tileData;
      SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
      tiles = (Tile*)(set->tiles + PTR_U32(&set->tiles));
      chunks = (Chunk*)(set->chunks + PTR_U32(&set->tiles));
      LayerRenderer_Reset(&l->gfx, &l->viewportLeftTopPixel, SCREEN_ADDR(l->bg >> 4), tiles, chunks, mapDef->maps[l->type]);
      (l->prevViewportLeftTopPixel).x = (l->prevViewportLeftTopPixel).y = -0x7FFFFFFF;
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      (l->scrollOffset).x = STAGE.nearShiftX >> 8;
      break;
    }
  }
}

static void GiantElevator_Layer6Draw(MapLayer* l, const MapDef* mapDef) {
  if (ELEVATOR_STEP < 10) {
    const u16 n = l->bg;
    SHADOW_BGHOFS(n >> 4) = STAGE.farPos.x >> 8;
    SHADOW_BGVOFS(n >> 4) = STAGE.farPos.y >> 8;
  } else {
    MapLayer_DrawGeneral(l, mapDef);
  }
}

// ボス戦が始まると加速しながら流れ, 流れた量に応じて BG マップを差し替える
static void GiantElevator_Layer7Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_90, 0, 0);
    Bg_LoadMapTo(SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, gBgMapOffsets, BG_GIANT_ELEVATOR_90, 0, 0);
    l->unk_10 = 0;
    l->unk_12 = 0;
    l->phase++;
  }

  if ((BOSS_BATTLE != 0) && (l->unk_12 < 0x800)) {
    l->unk_12 += 8;
  }
  l->unk_10 += l->unk_12 >> 8;

  if ((l->phase == 1) && (l->unk_10 >= 5376)) {
    Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_91, 0, 0);
    l->phase++;
  } else if ((l->phase == 2) && (l->unk_10 >= 5632)) {
    Bg_LoadMapTo(SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, gBgMapOffsets, BG_GIANT_ELEVATOR_93, 0, 0);
    l->phase++;
  } else if ((l->phase == 3) && (l->unk_10 >= 5888)) {
    Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_93, 0, 0);
    l->phase++;
  }
}

static void GiantElevator_Layer7Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  SHADOW_BGHOFS(n >> 4) = ((l->viewportLeftTopPixel).x - 5160) >> 2;
  SHADOW_BGVOFS(n >> 4) = l->unk_10;
}

static void GiantElevator_Layer8Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    Bg_LoadMap(n, gBgMapOffsets, BG_GIANT_ELEVATOR_92, 0, 0);
    l->unk_10 = 0;
    l->phase++;
  }
  if (BOSS_BATTLE != 0) {
    l->unk_10++;
  }
}

static void GiantElevator_Layer8Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  SHADOW_BGHOFS(n >> 4) = ((l->viewportLeftTopPixel).x - 5160) >> 7;
  SHADOW_BGVOFS(n >> 4) = l->unk_10 >> 2;
}

void GiantElevator_RemoveBreakableWall(void) {
  ShiftTiles(0xB4, 0x72, &sTileShift2);
  SET_FLAG(gRunProgress.progress.flags, FLAG_GIANT_ELEVATOR_WALL_BROKEN);
}
