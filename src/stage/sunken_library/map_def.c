#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "palette_animation.h"
#include "window.h"
#include "world.h"

#define STAGE (gWorld.work.sunkenLib)
#define ELECTRIC_WALL(l, i) (*((l)->work.sunkenLibLayer5.electricWalls + (i)))
#define ELECTRIC_CAGE (gWorld.state[0])  // ヴォルティールがエレクトリックケージで部屋中に電気を流している間 1 になる

// SunkenLibraryState.activePanims, 動かしているパレットアニメの組
enum SunkenLibraryPanims {
  PANIMS_TILESET0_4 = 1 << 0,  // tilesets[0] が 4 番のとき, PANIM_148, PANIM_149
  PANIMS_TILESET1_5 = 1 << 1,  // tilesets[1] が 5 番のとき, PANIM_153
};

Solid* CreateElectricWater(void);
Solid* CreateElectricWall(u8);
void ElectricField_Enable(Solid*);
void ElectricField_Disable(Solid*);

static void SunkenLibrary_Init(Coords32*);
static void SunkenLibrary_Update(Coords32*);
static void SunkenLibrary_Draw(Coords32*);
static void SunkenLibrary_Exit(Coords32*);

static const MapFunc sGfxRoutine[4] = {
    SunkenLibrary_Init,
    SunkenLibrary_Update,
    SunkenLibrary_Draw,
    SunkenLibrary_Exit,
};

static void SunkenLibrary_Init(Coords32* _) {
  ELECTRIC_CAGE = 0;
  STAGE.activePanims = 0;
  STAGE.leakageTimer = 0;
  STAGE.leakageSpark = 0;
  STAGE.theta = 0;
  STAGE.rng = 0;
  gWorld.sea = PIXEL(568);
  StartPaletteAnimation(PANIM_150, 0);
}

// 0x080134D4
static void SunkenLibrary_Update(Coords32* _) {
  if ((TILESET_ID(0) == ST_SUNKEN_LIBRARY) && (TILESET_IDX(0) == 4)) {
    if (!(STAGE.activePanims & PANIMS_TILESET0_4)) {
      STAGE.activePanims |= PANIMS_TILESET0_4;
      StartPaletteAnimation(PANIM_148, 0);
      StartPaletteAnimation(PANIM_149, 0);
    }
    StepPaletteAnimation(PANIM_148);
    StepPaletteAnimation(PANIM_149);
  } else if (STAGE.activePanims & PANIMS_TILESET0_4) {
    STAGE.activePanims ^= PANIMS_TILESET0_4;
    RemovePaletteAnimation(PANIM_148);
    RemovePaletteAnimation(PANIM_149);
  }

  if ((TILESET_ID(1) == ST_SUNKEN_LIBRARY) && (TILESET_IDX(1) == 5)) {
    if (!(STAGE.activePanims & PANIMS_TILESET1_5)) {
      STAGE.activePanims |= PANIMS_TILESET1_5;
      StartPaletteAnimation(PANIM_153, 0);
    }
    StepPaletteAnimation(PANIM_153);
  } else if (STAGE.activePanims & PANIMS_TILESET1_5) {
    STAGE.activePanims ^= PANIMS_TILESET1_5;
    RemovePaletteAnimation(PANIM_153);
  }

  StepPaletteAnimation(PANIM_150);

  if (STAGE.leakageTimer == 0) {
    if (STAGE.leakageSpark == 0) {
      STAGE.leakageSpark = (RANDOM(STAGE.rng) & 1) + 1;
      STAGE.leakageTimer = 8;
    } else {
      STAGE.leakageSpark = 0;
      STAGE.leakageTimer = ((RANDOM(STAGE.rng) % 58) & 0xF8) + 7;
    }
  }

  STAGE.leakageTimer--;
  STAGE.theta++;
  gWorld.sea = (SIN(STAGE.theta >> 1) * 24) + PIXEL(568);
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);
}

// 0x080136A0
static void SunkenLibrary_Draw(Coords32* _) {
  if ((TILESET_ID(0) == ST_SUNKEN_LIBRARY) && (TILESET_IDX(0) == 4)) {
    if (STAGE.leakageSpark != 0) {
      // NOTE: ((STAGE.leakageSpark * 2) + (STAGE.leakageTimer / 4)) で評価するとコンパイルが合わない
      LOAD_ANIM_TILES(0, ANIM_ELEC_LEAKAGE + (STAGE.leakageSpark * 2) + (STAGE.leakageTimer / 4));
    } else {
      LOAD_ANIM_TILES(ANIM_ELEC_LEAKAGE, ((STAGE.leakageTimer / 4) & 1));
    }
  }
}

static void SunkenLibrary_Exit(Coords32* _) {
  gWorld.sea = PIXEL(10240);
  RemovePaletteAnimation(PANIM_148);
  RemovePaletteAnimation(PANIM_149);
  RemovePaletteAnimation(PANIM_150);
  RemovePaletteAnimation(PANIM_151);
  RemovePaletteAnimation(PANIM_152);
  RemovePaletteAnimation(PANIM_153);
}

static void SunkenLibrary_Layer2Update(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer2Draw(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer2Exit(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer3Update(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer3Draw(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer3Exit(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer4Update(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer4Draw(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer5Update(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer5Draw(MapLayer*, const MapDef*);
static void SunkenLibrary_Layer5Exit(MapLayer*, const MapDef*);

static const MapLayerRoutine sSunkenLibraryLayerRoutine[6] = {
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
             [LAYER_UPDATE] = SunkenLibrary_Layer2Update,
             [LAYER_DRAW] = SunkenLibrary_Layer2Draw,
             [LAYER_EXIT] = SunkenLibrary_Layer2Exit,
             },
    [3] =
        {
             [LAYER_UPDATE] = SunkenLibrary_Layer3Update,
             [LAYER_DRAW] = SunkenLibrary_Layer3Draw,
             [LAYER_EXIT] = SunkenLibrary_Layer3Exit,
             },
    [4] =
        {
             [LAYER_UPDATE] = SunkenLibrary_Layer4Update,
             [LAYER_DRAW] = SunkenLibrary_Layer4Draw,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = SunkenLibrary_Layer5Update,
             [LAYER_DRAW] = SunkenLibrary_Layer5Draw,
             [LAYER_EXIT] = SunkenLibrary_Layer5Exit,
             },
};

// 0x080137C0
static void SunkenLibrary_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_SUNKEN_LIBRARY_67), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_SUNKEN_LIBRARY_68), SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[1] = 0xF3;
    gWindowRegBuffer.winin[2] |= 0xE;
    gWindowRegBuffer.winH.half[1] = 0xFF;
    l->unk_10 = 0;
    l->phase++;
  }
}

// 0x08013898
static void SunkenLibrary_Layer2Draw(MapLayer* l, const MapDef* _) {
  u16 n = l->bg;
  s32 deltaPixel = ((l->viewportLeftTopPixel).y - (gWorld.sea >> 8)) + 5;
  if (deltaPixel > 255) deltaPixel = 255;
  if (deltaPixel < -255) deltaPixel = -255;
  if (deltaPixel < 0) {
    gWindowRegBuffer.winV.half[1] = (-deltaPixel) & 0xFF;
  } else {
    gWindowRegBuffer.winV.half[1] = 0;
  }

  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x;
  SHADOW_BGVOFS(n >> 4) = deltaPixel;
}

static void SunkenLibrary_Layer2Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xE;
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// 水位が上がっている間は水面に電気を流し, 電気の明滅に合わせて半透明の濃さを変える
static void SunkenLibrary_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->screenBase | BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_SUNKEN_LIBRARY_69), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_SUNKEN_LIBRARY_70), SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->work.sunkenLib.electricWater = NULL;
    l->unk_10 = 0;
    l->phase++;
  }

  gWindowRegBuffer.winin[1] &= ~8;
  if (l->work.sunkenLib.electricWater == NULL) {
    l->work.sunkenLib.electricWater = CreateElectricWater();
  }

  if (gWorld.sea < PIXEL(552)) {
    if (++l->unk_10 > 19) {
      l->unk_10 = 4;
    }
    ElectricField_Enable(l->work.sunkenLib.electricWater);
    if (!isSoundPlaying(SE_UNK_124)) {
      PlaySound(SE_UNK_124);
    }
    if ((l->unk_10 & 1) && (RANDOM(STAGE.rng) & 1)) {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(10, 12);
      return;
    }
  } else {
    l->unk_10 = 3;
    ElectricField_Disable(l->work.sunkenLib.electricWater);
    if (isSoundPlaying(SE_UNK_124)) {
      StopSound(SE_UNK_124);
    }
  }
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);
}

// 水面を流れる電気を水面の高さに合わせて描く
static void SunkenLibrary_Layer3Draw(MapLayer* l, const MapDef* _) {
  u16 n = l->bg;
  s32 scy = ((l->viewportLeftTopPixel).y - (gWorld.sea >> 8)) + 5;
  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x;
  SHADOW_BGVOFS(n >> 4) = scy;
  LOAD_ANIM_TILES(ANIM_ELECARC, l->unk_10 >> 2);
}

static void SunkenLibrary_Layer3Exit(MapLayer* l, const MapDef* _) {
  Solid* p = l->work.sunkenLib.electricWater;
  if (p != NULL) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
  }
  if (isSoundPlaying(SE_UNK_124)) {
    StopSound(SE_UNK_124);
  }
}

static void SunkenLibrary_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | BGCNT_CHARBASE(1) | BGCNT_MOSAIC;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_SUNKEN_LIBRARY_71), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->phase++;
  }
  gWindowRegBuffer.winin[1] |= 8;
}

// 背景を画面の 3/4 の速さで流す
static void SunkenLibrary_Layer4Draw(MapLayer* l, const MapDef* _) {
  u16 n = l->bg;
  SHADOW_BGHOFS(n >> 4) = ((l->viewportLeftTopPixel).x * 3) >> 2;
  SHADOW_BGVOFS(n >> 4) = ((l->viewportLeftTopPixel).y * 3) >> 2;
}

// エレクトリックケージの間は部屋の壁と天井と床に電気を流し, 電気の明滅に合わせて半透明の濃さを変える
static void SunkenLibrary_Layer5Update(MapLayer* l, const MapDef* _) {
  s32 i;
  if (l->phase == 0) {
    for (i = 0; i < 4; i++) {
      ELECTRIC_WALL(l, i) = NULL;
    }
    l->unk_10 = 0;
    l->phase++;
  }

  if (ELECTRIC_CAGE) {
    l->unk_10++;
    for (i = 0; i < 4; i++) {
      if (ELECTRIC_WALL(l, i) == NULL) {
        ELECTRIC_WALL(l, i) = CreateElectricWall(i);
      }
    }
    if (!isSoundPlaying(SE_UNK_124)) {
      PlaySound(SE_UNK_124);
    }
    if ((l->unk_10 & 1) && (RANDOM(STAGE.rng) & 1)) {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(10, 12);
      return;
    }
  } else {
    for (i = 0; i < 4; i++) {
      Solid* p = ELECTRIC_WALL(l, i);
      if (p != NULL) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        ELECTRIC_WALL(l, i) = NULL;
      }
    }
    if (isSoundPlaying(SE_UNK_124)) {
      StopSound(SE_UNK_124);
    }
  }
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);
}

// エレクトリックケージの間だけ壁に電気が流れる絵を動かす
static void SunkenLibrary_Layer5Draw(MapLayer* l, const MapDef* mapDef) {
  if (!ELECTRIC_CAGE) {
    LOAD_ANIM_TILES(ANIM_ELECCAGE, 0);
  } else {
    LOAD_ANIM_TILES(ANIM_ELECCAGE, 1 + ((l->unk_10 >> 2) & 3));
  }
  MapLayer_DrawGeneral(l, mapDef);
}

static void SunkenLibrary_Layer5Exit(MapLayer* l, const MapDef* _) {
  s32 i;
  for (i = 0; i < 4; i++) {
    Solid* p = ELECTRIC_WALL(l, i);
    if (p != NULL) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  }
  if (isSoundPlaying(SE_UNK_124)) {
    StopSound(SE_UNK_124);
  }
}

#undef STAGE
