#include "bg.h"
#include "blend.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette.h"
#include "palette_animation.h"
#include "progress.h"
#include "stage/spacecraft.h"
#include "stagerun.h"
#include "world.h"

#define STAGE (gWorld.work.spacecraft)

static const u8 sSnowFrames[6];

#define SNOWY (gWorld.state[0])
#define CAPSULE_ROOM_STEP (gWorld.state[2])  // カプセルの部屋 (チャンク (16, 1)) が壊れていく進み, スクリプト (SET_STAGE_STATE(2, n)) が 1 から 4 まで進め, Layer5Update がチャンクを差し替える
#define OMEGA_SHOWN (gWorld.state[1])        // オメガ (Omega1g) が出ている間 1 になり, レイヤ 3 にオメガを出す

// SpacecraftState.activePanims, 動かしているパレットアニメの組
enum SpacecraftPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_5
  PANIMS_TILESET1_2 = 1 << 1,  // tilesets[1] が 2 番のとき, PANIM_9
  PANIMS_TILESET0_3 = 1 << 2,  // tilesets[0] が 3 番のとき, PANIM_6, PANIM_8
  PANIMS_TILESET1_4 = 1 << 3,  // tilesets[1] が 4 番のとき, PANIM_7, PANIM_10
};

static void Spacecraft_Init(Coords32* _) {
  SNOWY = 0;
  CAPSULE_ROOM_STEP = 0;
  STAGE.omega = NULL;
  STAGE.omegaCoord.x = PIXEL(4080);
  STAGE.omegaCoord.y = PIXEL(288);
  OMEGA_SHOWN = 0;
  STAGE.activePanims = 0;
  if (!IS_MISSION) {
    LoadChunk(16, 1, 48);
  }
}

// 0x0800B27C
static void Spacecraft_Update(Coords32* _) {
  if ((TILESET_ID(0) == ST_SPACECRAFT) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_5, 0);
    }
    StepPaletteAnimation(PANIM_5);
  } else if (STAGE.activePanims & PANIMS_TILESET0_0) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_5);
  }

  if ((TILESET_ID(1) == ST_SPACECRAFT) && (TILESET_IDX(1) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_2;
      StartPaletteAnimation(PANIM_9, 0);
    }
    StepPaletteAnimation(PANIM_9);
  } else if (STAGE.activePanims & PANIMS_TILESET1_2) {
    STAGE.activePanims ^= PANIMS_TILESET1_2;
    RemovePaletteAnimation(PANIM_9);
  }

  if ((TILESET_ID(0) == ST_SPACECRAFT) && (TILESET_IDX(0) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_3;
      StartPaletteAnimation(PANIM_6, 0);
      StartPaletteAnimation(PANIM_8, 0);
    }
    StepPaletteAnimation(PANIM_6);
    StepPaletteAnimation(PANIM_8);
  } else if (STAGE.activePanims & PANIMS_TILESET0_3) {
    STAGE.activePanims ^= PANIMS_TILESET0_3;
    RemovePaletteAnimation(PANIM_6);
    RemovePaletteAnimation(PANIM_8);
  }

  if ((TILESET_ID(1) == ST_SPACECRAFT) && (TILESET_IDX(1) == 4)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_4) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_4;
      StartPaletteAnimation(PANIM_7, 0);
      StartPaletteAnimation(PANIM_10, 0);
    }
    StepPaletteAnimation(PANIM_7);
    StepPaletteAnimation(PANIM_10);
  } else if (STAGE.activePanims & PANIMS_TILESET1_4) {
    STAGE.activePanims ^= PANIMS_TILESET1_4;
    RemovePaletteAnimation(PANIM_7);
    RemovePaletteAnimation(PANIM_10);
  }
}

static void Spacecraft_Draw(Coords32* _) { return; }

static void Spacecraft_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_5);
  RemovePaletteAnimation(PANIM_6);
  RemovePaletteAnimation(PANIM_7);
  RemovePaletteAnimation(PANIM_8);
  RemovePaletteAnimation(PANIM_9);
  RemovePaletteAnimation(PANIM_10);
}

static void Spacecraft_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = (l->bg << 16) >> 20;
    SHADOW_BGCNT(n) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
    SET_SHADOW_BGOFS(n, 0, 0);
    (l->work).spacecraft.frameCounter = 0;
    CpuFastCopy(BGMAP(BG_SPACECRAFT_OUTSIDE), SCREEN_ADDR(n), BG_SCREEN_SIZE);
    l->phase++;
  }
  (l->work).spacecraft.frameCounter++;
}

// 外の景色 (BG3) を走査線ごとにずらし, 下の帯は遠いほど遅く, 上の雲の帯は時間とともに横へ流す (ラスタースクロール)
// 下の 3 帯は一致, 残差は上の雲の帯で原典がレジスタ不足で spill する分 (29 命令), Tier A-C は試済 (y を判定の前に, i の使い回し, end の宣言の位置, 早期 return), 未: Tier D
NON_MATCH static void Spacecraft_Layer2Draw(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  s32 i = DISPLAY_HEIGHT - 1;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s16 end;
    u16 x;
    s16 y;

    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

    x = (l->viewportLeftTopPixel).x >> 1;
    y = (((l->viewportLeftTopPixel).y - 1440) >> 3) + 19;
    for (; (i >= 0) && (y + i > 128); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 2;
    y = (((l->viewportLeftTopPixel).y - 1440) >> 4) + 28;
    for (; (i >= 0) && (y + i > 128); i--) {
      buf[i] = (128 - i) << 16;
    }
    for (; (i >= 0) && (y + i > 119); i--) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 3;
    y = (((l->viewportLeftTopPixel).y - 1440) >> 5) + 32;
    for (; (i >= 0) && (y + i > 119); i--) {
      buf[i] = (119 - i) << 16;
    }
    for (; (i >= 0) && (y + i > 112); i--) {
      buf[i] = (y << 16) | x;
    }

    end = i;
    x = ((l->work).spacecraft.frameCounter >> 1) + ((l->viewportLeftTopPixel).x >> 2);
    y = (((l->viewportLeftTopPixel).y - 1280) >> 4) + 24;
    for (i = 0; (i <= end) && (y + i < 39); i++) {
      buf[i] = (y << 16) | x;
    }
    x = ((l->work).spacecraft.frameCounter >> 2) + ((l->viewportLeftTopPixel).x >> 3);
    y = (((l->viewportLeftTopPixel).y - 1280) >> 5) + 24;
    for (; (i <= end) && (y + i < 39); i++) {
      buf[i] = ((39 - i) << 16) | x;
    }
    for (; (i <= end) && (y + i < 53); i++) {
      buf[i] = (y << 16) | x;
    }
    x = ((l->work).spacecraft.frameCounter >> 3) + ((l->viewportLeftTopPixel).x >> 4);
    y = (((l->viewportLeftTopPixel).y - 1280) >> 6) + 24;
    for (; (i <= end) && (y + i < 53); i++) {
      buf[i] = ((53 - i) << 16) | x;
    }
    for (; (i <= end) && (y + i < 64); i++) {
      buf[i] = (y << 16) | x;
    }
    x = ((l->work).spacecraft.frameCounter >> 4) + ((l->viewportLeftTopPixel).x >> 5);
    y = (((l->viewportLeftTopPixel).y - 1280) >> 7) + 24;
    for (; (i <= end) && (y + i < 64); i++) {
      buf[i] = ((64 - i) << 16) | x;
    }
    for (; (i <= end) && (y + i < 72); i++) {
      buf[i] = (y << 16) | x;
    }
    x = ((l->work).spacecraft.frameCounter >> 5) + ((l->viewportLeftTopPixel).x >> 6);
    y = (((l->viewportLeftTopPixel).y - 1280) >> 8) + 24;
    for (; (i <= end) && (y + i < 72); i++) {
      buf[i] = ((72 - i) << 16) | x;
    }
    for (; (i <= end) && (y + i < 84); i++) {
      buf[i] = (y << 16) | x;
    }
    for (; i <= end; i++) {
      buf[i] = (114 - i) << 16;
    }
  }
#else
  INCFUNC("asm/func/Spacecraft_Layer2Draw.inc");
#endif
}

// オメガを描く BG を用意する
static void Spacecraft_Layer3Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
    MemCopy32(BGMAP(BG_SPACECRAFT_OMEGA), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    MemFill32(0, SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->phase++;
  }
}

// オメガを BG に描き, オメガの位置に合わせて BG をずらす
static void Spacecraft_Layer3Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (OMEGA_SHOWN) {
    gVideoRegBuffer.dispcnt |= (n << 8);
  } else {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
  }

  if (gWorld.map.reload_graphic) {
    MemCopy32(BGMAP(BG_SPACECRAFT_OMEGA), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    MemFill32(0, SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
  }
  if (STAGE.omega != NULL) {
    STAGE.omegaCoord.x = (STAGE.omega->pos).x;
    STAGE.omegaCoord.y = (STAGE.omega->pos).y;
    if (gWhitePaintFlags[STAGE.omega->invincibleID >> 5] & (1 << (STAGE.omega->invincibleID & 0x1F))) {
      gPaletteManager.unk_404 = 0x180;
      gPaletteManager.unk_406 = 0x20;
    }
  }
  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x - (STAGE.omegaCoord.x >> 8) + 48 + ((l->viewportOffset).x >> 8);
  SHADOW_BGVOFS(n >> 4) = (l->viewportLeftTopPixel).y - (STAGE.omegaCoord.y >> 8) + 144 + ((l->viewportOffset).y >> 8);
}

/*
雪を降らせる処理？
  ステージを歩いて宇宙船を発見するシーン
  シエルたちがネオアルカディアに襲われるシーン
で利用される
*/
static void Spacecraft_Layer4Update(MapLayer* l, const MapDef* _) {
  u16 eva;
  const u16 n = l->bg;

  // 初期化時, SNOWY が
  //   0 : 雪を降らせる(BG2を透明にしない)
  //   1 : 雪を降らせない(BG2を透明にする)
  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->screenBase | BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    RequestBgMapTransfer(BGMAP(BG_SPACECRAFT_SNOWFALL), (void*)SCREEN_BASE(n >> 4), 2048);
    gBlendRegBuffer.bldcnt = ((BLDCNT_TGT1_BG2) | (BLDCNT_TGT2_BD | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG0)) | BLDCNT_EFFECT_BLEND;
    if (SNOWY == 0) {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(16, 16);
    } else {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, 16);
    }
    l->unk_10 = 0;
    l->unk_12 = 0;
    l->phase++;
  }

  // SNOWY が 1 のときに、雪が降っている(BG2が完全に透明でない)ときは、徐々に透明にしていく
  if ((SNOWY != 0) && ((l->unk_10 & 0x1F) == 0) && (eva = (gBlendRegBuffer.bldalpha & 0x1F), eva != 0)) {
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(((eva - 1) & 0x1F), 16);
  }

  l->unk_10--;
  if (++l->unk_12 == 48) {
    l->unk_12 = 0;
  }
}

static void Spacecraft_Layer4Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x;
  SHADOW_BGVOFS(n >> 4) = l->unk_10 >> 2;
  LOAD_ANIM_TILES(ANIM_PROLOGUE_SNOW, sSnowFrames[(l->unk_12 >> 3) % 6]);
}

// 0x0800BC7C
static void Spacecraft_Layer4Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  return;
}

static void Spacecraft_Layer5Update(MapLayer* l, const MapDef* _) {
  switch (l->phase) {
    case 0: {
      if (CAPSULE_ROOM_STEP == 0) {
        return;
      }
      LoadChunk(16, 1, 52);
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (CAPSULE_ROOM_STEP == 1) {
        return;
      }
      LoadChunk(16, 1, 53);
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      if (CAPSULE_ROOM_STEP == 2) {
        return;
      }
      LoadChunk(16, 1, 54);
      l->phase++;
      FALLTHROUGH;
    }
    case 3: {
      if (CAPSULE_ROOM_STEP == 3) {
        return;
      }
      LoadChunk(16, 1, 48);
      l->phase++;
      break;
    }
  }
}

// オメガ (Omega1w) が自分を登録する
void Spacecraft_SetOmega(Boss* p) { STAGE.omega = p; }

// 落ちてくる氷ブロック
bool16 FUN_0800bd38(s32 x, s32 y) {
  u16* map;
  World* w;
  s32 row;
  register s32 col asm("r0");
  s32 offset;
  s32 idx1, idx2;
  TileID *block1, *block2;

  const s32 mx = TILE_POS(x) - 1;
  const s32 my = TILE_POS(y) - 1;

  w = &gWorld;
  map = (u16*)&w->map.tilemap;
  row = (map[0] * (s16)my);
  col = (s16)mx;

  idx1 = row + col + 2;
  block1 = &map[idx1];
  idx2 = row + col + (2 + 120);
  block2 = &map[idx2];
  return (*block1 != *block2);
}

// 落ちてくる氷ブロック
void FUN_0800bd78(s32 x, s32 y) {
  bool16 b;
  TileShift s;
  s16 x16 = TILE_POS(x) - 1;
  s16 y16 = TILE_POS(y) - 1;
  s.x = x16 + 120;
  s.y = y16;
  *((u32*)&s.width) = (2 << 16) | 2;
  b = FUN_0800bd38(x, y + PIXEL(48));
  if (!b) {
    *((u32*)&s.width) = (3 << 16) | (*((u32*)&s.width) & 0xFFFF);
  }
  ShiftTiles(x16, y16, &s);
}

// 落ちてくる氷ブロック
void FUN_0800bdd4(s32 x, s32 y) {
  TileShift s;
  s16 x16 = TILE_POS(x) - 1;
  s16 y16 = TILE_POS(y) - 1;
  s.x = x16 + 60;
  s.y = y16;
  *((u32*)&s.width) = (2 << 16) | 2;
  ShiftTiles(x16, y16, &s);
}

static const MapFunc sSpacecraftMapRoutine[4] = {
    Spacecraft_Init,
    Spacecraft_Update,
    Spacecraft_Draw,
    Spacecraft_Exit,
};

static const MapLayerRoutine sSpacecraftLayerRoutine[6] = {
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
             [LAYER_UPDATE] = Spacecraft_Layer2Update,
             [LAYER_DRAW] = Spacecraft_Layer2Draw,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = Spacecraft_Layer3Update,
             [LAYER_DRAW] = Spacecraft_Layer3Draw,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = Spacecraft_Layer4Update,
             [LAYER_DRAW] = Spacecraft_Layer4Draw,
             [LAYER_EXIT] = Spacecraft_Layer4Exit,
             },
    [5] =
        {
             [LAYER_UPDATE] = Spacecraft_Layer5Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

static const u8 sSnowFrames[6] = {0, 1, 2, 3, 2, 1};  // ANIM_PROLOGUE_SNOW のコマの順番
