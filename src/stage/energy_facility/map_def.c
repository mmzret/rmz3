#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette_animation.h"
#include "progress.h"
#include "stage/energy_facility.h"
#include "world.h"

#define STAGE (gWorld.work.eFacility)

// EnergyFacilityState.activePanims, 動かしているパレットアニメの組
enum EnergyFacilityPanims {
  PANIMS_TILESET1_3 = 1 << 0,  // tilesets[1] が 3 番のとき, PANIM_196
  PANIMS_TILESET1_1 = 1 << 1,  // tilesets[1] が 1 番のとき, PANIM_197
  PANIMS_TILESET1_4 = 1 << 2,  // tilesets[1] が 4 番のとき, PANIM_192..194 (明かりの点いたエリアに応じて)
};

// EnergyFacility_GetArea の戻り値, 0..5 はエリアの番号 (eFacilityLitAreas のビット番号)
#define AREA_NONE 6  // どのエリアにも入っていない

static const u8 sWallFrames[9];

Solid* CreateStructuralSteel(s32, s32, u8, u8, u8);

// l->work.eFacility.steels[i] と同じ, 添字で書くと番地の足し方が変わって一致しないので足し算で書く
#define STEEL(l, i) (*((l)->work.eFacility.steels + (i)))

static void EnergyFacility_Init(Coords32*);
static void EnergyFacility_Update(Coords32*);
static void EnergyFacility_Draw(Coords32*);
static void EnergyFacility_Exit(Coords32*);

static const MapFunc sEnergyFacilityMapRoutine[4] = {
    EnergyFacility_Init,
    EnergyFacility_Update,
    EnergyFacility_Draw,
    EnergyFacility_Exit,
};

static void EnergyFacility_Init(Coords32* _) {
  gRunProgress.progress.eFacilityLitAreas |= (1 << 6);
  STAGE.activePanims = 0;
  STAGE.crystalTimer = 0;
  STAGE.unk_00e = 0;
  STAGE.wallTimer = 0;
  STAGE.fanPhase = 0;
  STAGE.meterTimer = 0;
  STAGE.liquidTimer = 0;
  STAGE.unk_016 = 0;
  STAGE.fanSpeed = 0;
  STAGE.unk_013 = 0;
  gWorld.state[0] = 0;
  STAGE.hookRailPos[0] = 0;
  STAGE.hookRailPos[1] = 0;
}

static void EnergyFacility_Update(Coords32* _) {
  if ((TILESET_ID(1) == ST_E_FACILITY) && (TILESET_IDX(1) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_3;
      StartPaletteAnimation(PANIM_196, 0);
    }
    StepPaletteAnimation(PANIM_196);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_3)) {
    STAGE.activePanims ^= PANIMS_TILESET1_3;
    RemovePaletteAnimation(PANIM_196);
  }

  if ((TILESET_ID(1) == ST_E_FACILITY) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_197, 0);
    }
    StepPaletteAnimation(PANIM_197);
    STAGE.crystalTimer++;
    if (STAGE.crystalTimer == 27) {
      STAGE.crystalTimer = 0;
    }

  } else if ((STAGE.activePanims & PANIMS_TILESET1_1)) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_197);
  }

  if ((TILESET_ID(1) == ST_E_FACILITY) && (TILESET_IDX(1) == 4)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_4) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_4;
    }

    if ((gRunProgress.progress.eFacilityLitAreas & (1 << 0)) && (++STAGE.liquidTimer == 24)) {
      STAGE.liquidTimer = 0;
    }
    if ((gRunProgress.progress.eFacilityLitAreas & (1 << 1)) && (++STAGE.meterTimer == 32)) {
      STAGE.meterTimer = 0;
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 2)) {
      STAGE.unk_00e++;
      if (STAGE.unk_00e == 576) {
        STAGE.unk_00e = 0;
      }
      if (STAGE.unk_00e == 0) {
        RemovePaletteAnimation(PANIM_192);
      } else if (STAGE.unk_00e == 198) {
        StartPaletteAnimation(PANIM_192, 0);
      }
      StepPaletteAnimation(PANIM_192);
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 3)) {
      if (STAGE.fanSpeed < 64) {
        STAGE.fanSpeed++;
      }
      STAGE.fanPhase += STAGE.fanSpeed;
      if (STAGE.fanPhase > 768) {
        STAGE.fanPhase -= 768;
      }
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 4)) {
      if (STAGE.unk_013 < 64) {
        STAGE.unk_013++;
      }
      STAGE.unk_016 += STAGE.unk_013;
      if (STAGE.unk_016 > 512) {
        STAGE.unk_016 -= 384;
      }
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 5)) {
      if (STAGE.wallTimer == 0) {
        StartPaletteAnimation(PANIM_193, 0);
      }
      if (STAGE.wallTimer <= 90) {
        if (STAGE.wallTimer == 90) {
          RemovePaletteAnimation(PANIM_193);
          StartPaletteAnimation(PANIM_194, 0);
        }
        STAGE.wallTimer++;
      }
      StepPaletteAnimation(PANIM_193);
      StepPaletteAnimation(PANIM_194);
    }

  } else if ((STAGE.activePanims & PANIMS_TILESET1_4)) {
    STAGE.activePanims ^= PANIMS_TILESET1_4;
    RemovePaletteAnimation(PANIM_192);
    RemovePaletteAnimation(PANIM_193);
    RemovePaletteAnimation(PANIM_194);
    STAGE.unk_00e = 0;
    STAGE.wallTimer = 0;
  }

  // hookRailPos は 52768 * 16 ピクセルで折り返す, 52768 はフックが回る 2 本のレールの長さ 1552 と 544 の最小公倍数
  if (gWorld.state[0] == 0) {
    STAGE.hookRailPos[0]++;
    if (STAGE.hookRailPos[0] == 52768 * 16) {
      STAGE.hookRailPos[0] = 0;
    }
    STAGE.hookRailPos[1]--;
    if (STAGE.hookRailPos[1] < 0) {
      STAGE.hookRailPos[1] = 52768 * 16 - 1;
    }
  } else {
    STAGE.hookRailPos[0]--;
    if (STAGE.hookRailPos[0] < 0) {
      STAGE.hookRailPos[0] = 52768 * 16 - 1;
    }
    STAGE.hookRailPos[1]++;
    if (STAGE.hookRailPos[1] == 52768 * 16) {
      STAGE.hookRailPos[1] = 0;
    }
  }
}

// 明かりの点いたエリアのタイルアニメを読み込む
// unk_00e のアニメもエリア 1 の明かりで決めている (Update はエリア 2 の明かりで unk_00e を進める)
static void EnergyFacility_Draw(Coords32* _) {
  if ((TILESET_ID(1) == ST_E_FACILITY) && (TILESET_IDX(1) == 1)) {
    LOAD_ANIM_TILES(ANIM_EFACILITY_CRYSTAL, STAGE.crystalTimer / 9);
  }

  if ((TILESET_ID(1) == ST_E_FACILITY) && (TILESET_IDX(1) == 4)) {
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 0)) {
      LOAD_ANIM_TILES(ANIM_EFACILITY_LIQUID, STAGE.liquidTimer / 3);
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 1)) {
      LOAD_ANIM_TILES(ANIM_ELEC_METER, STAGE.meterTimer >> 3);
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 1)) {
      if (STAGE.unk_00e < 180) {
        LOAD_ANIM_TILES(ANIM_UNK93, 0);
      } else if (STAGE.unk_00e < 198) {
        LOAD_ANIM_TILES(ANIM_UNK93, 1 + (STAGE.unk_00e - 180) / 6);
      } else if (STAGE.unk_00e < 378) {
        LOAD_ANIM_TILES(ANIM_UNK93, 4);
      } else if (STAGE.unk_00e < 396) {
        LOAD_ANIM_TILES(ANIM_UNK93, 3 - (STAGE.unk_00e - 378) / 6);
      } else {
        LOAD_ANIM_TILES(ANIM_UNK93, 0);
      }
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 3)) {
      LOAD_ANIM_TILES(ANIM_FAN, ((STAGE.fanPhase / 3) >> 6) & 1);
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 4)) {
      LOAD_ANIM_TILES(ANIM_EFACILITY124, (STAGE.unk_016 >> 7) & 3);
    }
    if (gRunProgress.progress.eFacilityLitAreas & (1 << 5)) {
      s8 i;
      for (i = 0; STAGE.wallTimer > sWallFrames[i]; i++) {
      }
      LOAD_ANIM_TILES(ANIM_UNK101, i);
    }
  }
}

static void EnergyFacility_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_192);
  RemovePaletteAnimation(PANIM_193);
  RemovePaletteAnimation(PANIM_194);
  RemovePaletteAnimation(PANIM_196);
  RemovePaletteAnimation(PANIM_197);
  RemovePaletteAnimation(PANIM_198);
}

static void EnergyFacility_Layer2Update(MapLayer*, const MapDef*);
static void EnergyFacility_Layer3Update(MapLayer*, const MapDef*);
static void EnergyFacility_Layer3Draw(MapLayer*, const MapDef*);
static void EnergyFacility_Layer4Update(MapLayer*, const MapDef*);
static void EnergyFacility_Layer4Draw(MapLayer*, const MapDef*);
static void EnergyFacility_Layer4Exit(MapLayer*, const MapDef*);
static void EnergyFacility_Layer5Update(MapLayer*, const MapDef*);
static void EnergyFacility_Layer5Exit(MapLayer*, const MapDef*);
static void EnergyFacility_Layer6Update(MapLayer*, const MapDef*);
static void EnergyFacility_Layer6Exit(MapLayer*, const MapDef*);

// clang-format off
static const MapLayerRoutine sEnergyFacilityLayerRoutine[7] = {
    [0] = {
      [LAYER_UPDATE] = NULL,
      [LAYER_DRAW]   = NULL,
      [LAYER_EXIT]   = NULL,
    },
    [1] = {
      [LAYER_UPDATE] = NULL,
      [LAYER_DRAW]   = MapLayer_DrawGeneral,
      [LAYER_EXIT]   = NULL,
    },
    [2] = {
      [LAYER_UPDATE] = EnergyFacility_Layer2Update,
      [LAYER_DRAW]   = MapLayer_DrawGeneral,
      [LAYER_EXIT]   = NULL,
    },
    [3] = {
      [LAYER_UPDATE] = EnergyFacility_Layer3Update,
      [LAYER_DRAW]   = EnergyFacility_Layer3Draw,
      [LAYER_EXIT]   = NULL,
    },
    [4] = {
      [LAYER_UPDATE] = EnergyFacility_Layer4Update,
      [LAYER_DRAW]   = EnergyFacility_Layer4Draw,
      [LAYER_EXIT]   = EnergyFacility_Layer4Exit,
    },
    [5] = {
      [LAYER_UPDATE] = EnergyFacility_Layer5Update,
      [LAYER_DRAW]   = MapLayer_DrawGeneral,
      [LAYER_EXIT]   = EnergyFacility_Layer5Exit,
    },
    [6] = {
      [LAYER_UPDATE] = EnergyFacility_Layer6Update,
      [LAYER_DRAW]   = MapLayer_DrawGeneral,
      [LAYER_EXIT]   = EnergyFacility_Layer6Exit,
    },
};
// clang-format on

static u8 EnergyFacility_GetArea(Coords32* pixels) {
  if (pixels->x < 960) {
    if (pixels->y < 448) {
      return AREA_NONE;
    }
    if (pixels->y < 608) {
      return 0;
    }
  }

  if (pixels->x < 1680) {
    if (pixels->y >= 288) {
      return 1;
    }
  }

  if (pixels->x < 2400) {
    return 2;
  }

  if (pixels->x < 3248) {
    return 3;
  }

  if (pixels->x < 3968) {
    return AREA_NONE;
  }

  if (pixels->x < 5040) {
    if (pixels->y >= 608) {
      return 4;
    }
  }

  if (pixels->x < 5168) {
    return 5;
  }

  return AREA_NONE;
}

static void EnergyFacility_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) &= 0xFFFC;
    SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(3);
    (l->scrollRate).x = 0xC0;
    l->phase++;
  }

  if ((l->viewportLeftTopPixel).x < DISPLAY_WIDTH * 9) {
    (l->scrollOffset).x = 420;
  } else {
    (l->scrollOffset).x = 600;
  }
}

static void EnergyFacility_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(3) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    Bg_LoadMap(n, gBgMapOffsets, BG_ENERGY_FACILITY_79, 0, 0);
    l->phase++;
  }
}

// BG の 55 行目までは横に 1/2, それより下は 3/4 の速さで流すラスタースクロール
static void EnergyFacility_Layer3Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  s16 x = (l->viewportLeftTopPixel).x >> 1;
  s16 y = (l->viewportLeftTopPixel).y - 224;
  u32* buf;

  SHADOW_BGHOFS(n >> 4) = x;
  SHADOW_BGVOFS(n >> 4) = y;

  buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    Intr_RequestRaster32(buf, REG_ADDR_BG2HOFS, 4);
    for (i = 0; (y + i < 56) && (i < DISPLAY_HEIGHT); i++) {
      buf[i] = (y << 16) | (x & 0xFFFF);
    }
    for (; i < DISPLAY_HEIGHT; i++) {
      buf[i] = (y << 16) | (Q8_MUL_FLOOR((l->viewportLeftTopPixel).x, Q8(0.75)) & 0xFFFF);
    }
  }
}

// 0x0801270C
static void EnergyFacility_Layer4Update(MapLayer* l, const MapDef* _) {
  u8 bit;

  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    Bg_LoadMap(n, gBgMapOffsets, BG_ENERGY_FACILITY_80, 0, 0);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    l->unk_10 = 64;
    l->unk_12 = 0;
    l->phase++;
  }

  bit = EnergyFacility_GetArea(&l->viewportLeftTopPixel);
  if ((gRunProgress.progress.eFacilityLitAreas >> bit) & 1) {
    if (l->unk_10 < 64) {
      l->unk_10++;
    }
  } else if (32 < l->unk_10) {
    l->unk_10--;
  }
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, l->unk_10 >> 2);

  if ((TILESET_ID(1) == ST_E_FACILITY) && (TILESET_IDX(1) == 4)) {
    if ((gRunProgress.progress.eFacilityLitAreas >> bit) & 1) {
      if (!(l->unk_12 & (1 << 0))) {
        l->unk_12 |= (1 << 0);
        RemovePaletteAnimation(PANIM_243);
        StartPaletteAnimation(PANIM_191, 0);
      }
    } else {
      if (l->unk_12 & (1 << 0)) {
        l->unk_12 &= 0xFE;
        RemovePaletteAnimation(PANIM_191);
        StartPaletteAnimation(PANIM_243, 0);
      }
    }
  } else {
    l->unk_12 &= 0xFE;
    RemovePaletteAnimation(PANIM_191);
    RemovePaletteAnimation(PANIM_243);
  }

  if ((TILESET_ID(0) == ST_E_FACILITY) && (TILESET_IDX(0) == 0)) {
    if ((gRunProgress.progress.eFacilityLitAreas & (1 << 1)) && !(l->unk_12 & (1 << 1))) {
      l->unk_12 |= (1 << 1);
      StartPaletteAnimation(PANIM_195, 0);
    }
  } else {
    l->unk_12 &= 0xFD;
    RemovePaletteAnimation(PANIM_195);
  }

  StepPaletteAnimation(PANIM_191);
  StepPaletteAnimation(PANIM_195);
  StepPaletteAnimation(PANIM_243);
}

static void EnergyFacility_Layer4Draw(MapLayer* l, const MapDef* _) {
  // nop
  return;
}

static void EnergyFacility_Layer4Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  RemovePaletteAnimation(PANIM_191);
  RemovePaletteAnimation(PANIM_195);
  RemovePaletteAnimation(PANIM_243);
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// ANIM_UNK101 のコマごとに, そのコマを出し終える wallTimer の値
static const u8 sWallFrames[9] = {6, 12, 18, 24, 42, 72, 78, 90, 100};

static void EnergyFacility_Layer5Update(MapLayer* l, const MapDef* _) {
  s16 i;
  if (l->phase == 0) {
    for (i = 0; i < 6; i++) {
      STEEL(l, i) = NULL;
    }
    l->phase++;
  } else {
    for (i = 0; i < 6; i++) {
      if (STEEL(l, i) == NULL) {
        STEEL(l, i) = CreateStructuralSteel(PIXEL(6304), PIXEL(376), i, 0, 0);
      }
    }
  }
}

static void EnergyFacility_Layer5Exit(MapLayer* l, const MapDef* _) {
  s16 i;
  for (i = 0; i < 6; i++) {
    Solid* p = STEEL(l, i);
    if (p != NULL) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      STEEL(l, i) = NULL;
    }
  }
}

static void EnergyFacility_Layer6Update(MapLayer* l, const MapDef* _) {
  s16 i;
  if (l->phase == 0) {
    for (i = 0; i < 4; i++) {
      STEEL(l, i) = NULL;
    }
    l->phase++;
  } else {
    for (i = 0; i < 4; i++) {
      if (STEEL(l, i) == NULL) {
        STEEL(l, i) = CreateStructuralSteel(PIXEL(10016), PIXEL((i * 3 + 19) * 16 + 8), i >> 1, i & 1, 1);
      }
    }
  }
}

static void EnergyFacility_Layer6Exit(MapLayer* l, const MapDef* _) {
  s16 i;
  for (i = 0; i < 4; i++) {
    Solid* p = STEEL(l, i);
    if (p != NULL) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      STEEL(l, i) = NULL;
    }
  }
}

// c のいるエリアの明かりが点いていれば, その明かりの位置を返す
Coords32* EnergyFacility_GetAreaTarget(Coords32* c) {
  Coords32 pixels;
  pixels.x = c->x >> 8;
  pixels.y = c->y >> 8;
  if ((gWorld.map.id & 0x7F) == ST_E_FACILITY) {
    u8 area = EnergyFacility_GetArea(&pixels);
    if ((area != AREA_NONE) && ((gRunProgress.progress.eFacilityLitAreas >> area) & 1)) {
      if ((area == 2) && (c->x > PIXEL(2160))) {
        return (Coords32*)&sArea2EastLightCoord;
      }
      return (Coords32*)&sAreaLightCoords[area];
    }
  }
  return NULL;
}
