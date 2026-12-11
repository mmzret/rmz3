#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette_animation.h"
#include "progress.h"
#include "solid.h"
#include "stage/ocean.h"
#include "stagerun.h"
#include "window.h"
#include "world.h"

#define STAGE (gWorld.work.ocean)

// OceanState.activePanims, 動かしているパレットアニメの組
enum OceanPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_229, PANIM_230
  PANIMS_TILESET1_1 = 1 << 1,  // tilesets[1] が 1 番のとき, PANIM_231, PANIM_232, PANIM_233, PANIM_234
  PANIMS_TILESET0_2 = 1 << 2,  // tilesets[0] が 2 番のとき, PANIM_235
  PANIMS_TILESET0_3 = 1 << 3,  // tilesets[0] が 3 番のとき, PANIM_236, PANIM_237, PANIM_238, PANIM_239
};

static TileShift sTileShift_080fecc4 = {
    0,
    0,  // x16, y16
    1,
    1,  // width, height
};  // 0x080FECC4

static const s32 sOceanSeaLevels[5];
static const Coords32 sSeaLevelButtonCoords[4];
static const u16 sPillarPatches[2][2 + (1 * 4)];

static void Ocean_Init(Coords32*);
static void Ocean_Update(Coords32*);
static void Ocean_Draw(Coords32*);
static void Ocean_Exit(Coords32*);

static const MapFunc sOceanMapRoutine[4] = {
    Ocean_Init,
    Ocean_Update,
    Ocean_Draw,
    Ocean_Exit,
};

Solid* CreateSeaLevelButton(u8, Coords32*);

static void Ocean_Init(Coords32* _) {
  s8 i;
  u8 unpressed;
  Coords32* c;
  Solid** btn;
  Solid* b;
  STAGE.activePanims = 0;
  STAGE.aquariumTimer = 0;
  STAGE.pumpTimer = 0;
  unpressed = (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1) == 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2) == 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3) == 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4) == 0);
  gWorld.sea = sOceanSeaLevels[unpressed];

  for (i = 0; i < 4; i++) {
    u8 idx = i;
    c = (Coords32*)&sSeaLevelButtonCoords[i];
    b = CreateSeaLevelButton(idx, c);
    btn = &STAGE.btns[i];
    *btn = b;
  }
}

// 押したボタンの数に応じて水位を下げ, 押したボタンの脇の柱を差し替える
static void Ocean_Update(Coords32* _) {
  u8 unpressed;

  if ((TILESET_ID(0) == ST_OCEAN) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_229, 0);
      StartPaletteAnimation(PANIM_230, 0);
    }
    StepPaletteAnimation(PANIM_229);
    StepPaletteAnimation(PANIM_230);

  } else if ((STAGE.activePanims & PANIMS_TILESET0_0)) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_229);
    RemovePaletteAnimation(PANIM_230);
  }

  if ((TILESET_ID(1) == ST_OCEAN) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_231, 0);
      StartPaletteAnimation(PANIM_232, 0);
      StartPaletteAnimation(PANIM_233, 0);
      StartPaletteAnimation(PANIM_234, 0);
    }
    StepPaletteAnimation(PANIM_231);
    StepPaletteAnimation(PANIM_232);
    StepPaletteAnimation(PANIM_233);
    StepPaletteAnimation(PANIM_234);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_1)) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_231);
    RemovePaletteAnimation(PANIM_232);
    RemovePaletteAnimation(PANIM_233);
    RemovePaletteAnimation(PANIM_234);
  }

  if ((TILESET_ID(0) == ST_OCEAN) && (TILESET_IDX(0) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_2;
      StartPaletteAnimation(PANIM_235, 0);
      STAGE.aquariumTimer = 0;
      STAGE.pumpTimer = 0;
    }
    StepPaletteAnimation(PANIM_235);
    STAGE.aquariumTimer++;
    if (STAGE.aquariumTimer == 64) {
      STAGE.aquariumTimer = 0;
    }
    STAGE.pumpTimer++;
    if (STAGE.pumpTimer == 9) {
      STAGE.pumpTimer = 0;
    }

  } else if ((STAGE.activePanims & PANIMS_TILESET0_2)) {
    STAGE.activePanims ^= PANIMS_TILESET0_2;
    RemovePaletteAnimation(PANIM_235);
  }

  if ((TILESET_ID(0) == ST_OCEAN) && (TILESET_IDX(0) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_3;
      StartPaletteAnimation(PANIM_236, 0);
      StartPaletteAnimation(PANIM_237, 0);
      StartPaletteAnimation(PANIM_238, 0);
      StartPaletteAnimation(PANIM_239, 0);
    }
    StepPaletteAnimation(PANIM_236);
    StepPaletteAnimation(PANIM_237);
    StepPaletteAnimation(PANIM_238);
    StepPaletteAnimation(PANIM_239);

  } else if ((STAGE.activePanims & PANIMS_TILESET0_3)) {
    STAGE.activePanims ^= PANIMS_TILESET0_3;
    RemovePaletteAnimation(PANIM_236);
    RemovePaletteAnimation(PANIM_237);
    RemovePaletteAnimation(PANIM_238);
    RemovePaletteAnimation(PANIM_239);
  }

  unpressed = (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1) == 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2) == 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3) == 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4) == 0);
  if (gWorld.sea < sOceanSeaLevels[unpressed]) {
    gWorld.sea += 0x40;
  }

  if (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1) && (gWorld.map.tilemap[MAP_OFFSET(gWorld.map.tilemap, 190, 52)] == 0x1C2)) {
    PatchTileMap(182, 52, sPillarPatches[0]);
    PatchTileMap(190, 52, sPillarPatches[1]);
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2) && (gWorld.map.tilemap[MAP_OFFSET(gWorld.map.tilemap, 311, 55)] == 0x1C2)) {
    PatchTileMap(290, 55, sPillarPatches[0]);
    PatchTileMap(311, 55, sPillarPatches[1]);
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3) && (gWorld.map.tilemap[MAP_OFFSET(gWorld.map.tilemap, 539, 56)] == 0x1C2)) {
    PatchTileMap(539, 56, sPillarPatches[1]);
  }
  if (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4) && (gWorld.map.tilemap[MAP_OFFSET(gWorld.map.tilemap, 644, 54)] == 0x1C0)) {
    PatchTileMap(644, 54, sPillarPatches[0]);
  }
}

static void Ocean_Draw(Coords32* _) {
  if ((TILESET_ID(0) == ST_OCEAN) && (TILESET_IDX(0) == 2)) {
    LOAD_ANIM_TILES(ANIM_OCEAN_AQUARIUM, STAGE.aquariumTimer >> 3);
    LOAD_ANIM_TILES(ANIM_PROPELLER_PUMP, STAGE.pumpTimer / 3);
  }
}

static void Ocean_Exit(Coords32* _) {
  s8 i;
  RemovePaletteAnimation(PANIM_229);
  RemovePaletteAnimation(PANIM_230);
  RemovePaletteAnimation(PANIM_231);
  RemovePaletteAnimation(PANIM_232);
  RemovePaletteAnimation(PANIM_233);
  RemovePaletteAnimation(PANIM_234);
  RemovePaletteAnimation(PANIM_235);
  RemovePaletteAnimation(PANIM_236);
  RemovePaletteAnimation(PANIM_237);
  RemovePaletteAnimation(PANIM_238);
  RemovePaletteAnimation(PANIM_239);
  for (i = 0; i < 4; i++) {
    Solid* btn = (*(&STAGE.btns))[i];
    btn->flags &= ~DISPLAY;
    btn->flags &= ~FLIPABLE;
    EXIT_BODY(btn);
    SET_SOLID_ROUTINE(btn, ENTITY_DISAPPEAR);
  }
}

// 0x0800D110
static void Ocean_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = (l->bg << 16) >> 20;
    SHADOW_BGCNT(n) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;
    SET_SHADOW_BGOFS(n, 0, 0);
    CpuFastCopy(BGMAP(BG_OCEAN_45), SCREEN_ADDR(n), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_OCEAN_46), SCREEN_ADDR(n) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | (BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD);  // 0x3B44
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);                                                                                                           // 0x0C04
    (l->work).ocean.frameCounter = 0;
    l->phase++;
  }
  (l->work).ocean.frameCounter++;
}

/**
 * @note SunkenLibrary_Layer2Update の処理と似ているので多分水面の処理
 * @note 0x0800D1C8
 */
static void Ocean_Layer2Draw(MapLayer* l, const MapDef* _) {
  u16 n = l->bg;
  s32 scy = ((l->viewportLeftTopPixel).y - (gWorld.sea >> 8)) + 5 - (SIN((l->work).ocean.frameCounter) >> 6);
  if (scy < -180) scy = -180;
  if (scy < 0) {
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[1] = 0xFB;
    gWindowRegBuffer.winin[2] |= 0x0E;
    gWindowRegBuffer.winH.half[1] = 0xFF;
    gWindowRegBuffer.winV.half[1] = (-scy) & 0xFF;
  } else {
    gWindowRegBuffer.winV.half[1] = 0;
  }
  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x;
  SHADOW_BGVOFS(n >> 4) = scy;
}

// 0x0800D264
static void Ocean_Layer2Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xE;
}

// 0x0800D28C
static void Ocean_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = (l->bg << 16) >> 20;
    SHADOW_BGCNT(n) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;  // 0x8044
    SET_SHADOW_BGOFS(n, 0, 0);
    CpuFastCopy(BGMAP(BG_OCEAN_43), SCREEN_ADDR(n), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_OCEAN_44), SCREEN_ADDR(n) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->phase++;
  }
}

// BG3 を走査線ごとにずらし, 上の帯と下の帯の間を斜めにつないだ遠景を作る (ラスタースクロール)
static void Ocean_Layer3Draw(MapLayer* l, const MapDef* _) {
  s32 i = DISPLAY_HEIGHT - 1;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    u16 x;
    s16 nearX, prev, cur;
    s32 dx, slopeX, slopeY;

    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

    // 画面の下から埋める, 下の帯は横に 1/2 の速さで流す
    x = ((l->viewportLeftTopPixel).x - 240) >> 1;
    prev = cur = ((l->viewportLeftTopPixel).y - 192) >> 1;
    for (; (i >= 0) && (i + cur > 135); i--) {
      buf[i] = (cur << 16) | x;
    }

    // 間の帯は, 下の帯の位置から上の帯の位置へラインごとに少しずつずらしてつなぐ
    dx = (l->viewportLeftTopPixel).x - 240;
    nearX = dx / 3;
    x = dx >> 2;
    cur = Q8_MUL_FLOOR((l->viewportLeftTopPixel).y - 192, Q8(0.375)) + 16;
    slopeX = ((nearX - (s16)x) << 12) / (cur - prev + 16);
    slopeY = 0x10000 / (cur - prev + 16) - 0x1000;
    for (; (i >= 0) && (i + cur > 119); i--) {
      buf[i] = ((prev - ((slopeY * (135 - prev - i)) >> 12)) << 16) | ((nearX - (((135 - prev - i) * slopeX) >> 12)) & 0xFFFF);
    }

    // 上の帯は横に 1/4 の速さで流す
    for (; i >= 0; i--) {
      buf[i] = (cur << 16) | x;
    }
  }
}

static void Ocean_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = (l->bg << 16) >> 20;
    SHADOW_BGCNT(n) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;  // 0x8044
    SET_SHADOW_BGOFS(n, 0, 0);
    CpuFastCopy(BGMAP(BG_OCEAN_57), SCREEN_ADDR(n), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_OCEAN_56), SCREEN_ADDR(n) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->phase++;
  }
}

// 0x0800D518
static void Ocean_Layer4Draw(MapLayer* l, const MapDef* _) {
  const u16 n = (l->bg << 16) >> 20;
  SHADOW_BGHOFS(n) = (l->viewportLeftTopPixel).x >> 1;
  SHADOW_BGVOFS(n) = ((l->viewportLeftTopPixel).y >> 1) - 96;
}

// 0x0800D544
static void Ocean_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = PIXEL(1);
    (l->scrollRate).y = PIXEL(1) / 2;
    (l->scrollOffset).x = 0;
    (l->scrollOffset).y = 320;
    l->phase++;
  }
}

// 0x0800D568
static void Ocean_Layer6Update(MapLayer* l, const MapDef* _) {
  if ((l->viewportLeftTopPixel).x > 6496 && (l->viewportLeftTopPixel).x < 6944) {
    if (!isSoundPlaying(SE_UNK_e1)) PlaySound(SE_UNK_e1);
    SetStageNoiseVolume(SE_UNK_e1);
  } else {
    if (isSoundPlaying(SE_UNK_e1)) StopSound(SE_UNK_e1);
  }
}

static const MapLayerRoutine sOceanLayerRoutine[7] = {
    [0] = {NULL,               NULL,                 NULL            },
    [1] = {NULL,               MapLayer_DrawGeneral, NULL            },
    [2] = {Ocean_Layer2Update, Ocean_Layer2Draw,     Ocean_Layer2Exit},
    [3] = {Ocean_Layer3Update, Ocean_Layer3Draw,     NULL            },
    [4] = {Ocean_Layer4Update, Ocean_Layer4Draw,     NULL            },
    [5] = {Ocean_Layer5Update, MapLayer_DrawGeneral, NULL            },
    [6] = {Ocean_Layer6Update, MapLayer_DrawGeneral, NULL            },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// チャージリコイルロッドで壊した壁のタイルを消す
void Ocean_RemoveBreakableWall(Coords32* c) {
  static const u16 sPatch[2 + (2 * 2)] = {2, 2, 0, 0, 0, 0};  // 0x0833CDA8
  PatchTileMap(31, 37, sPatch);
}

// 潜水艇が崩せる柱のブロックか, ステージの 800 ドット下に崩した後の形が置いてあり, それと違うタイルなら崩せる
static bool16 Ocean_IsBreakableBlock(s32 x, s32 y) {
  if (y >= PIXEL(480) && y < PIXEL(960)) {
    World* w = &gWorld;
    return GET_TILE(&w->map, x >> 12, y >> 12) != GET_TILE(&w->map, x >> 12, (y + PIXEL(800)) >> 12);
  }
  return FALSE;
}

// チルドレの潜水艇 (ChildreShip) が触れた柱のブロックを, 800 ドット下にある崩した後の形に差し替える
bool16 Ocean_BreakBlock(s32 x, s32 y) {
  TileShift val = sTileShift_080fecc4;
  if (!Ocean_IsBreakableBlock(x, y)) return FALSE;

  val.x = x >> 12;
  val.y = (y + PIXEL(800)) >> 12;
  ShiftTiles(x >> 12, y >> 12, (const TileShift*)&val);
  return TRUE;
}
