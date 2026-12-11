#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette_animation.h"
#include "tileset_anims.h"
#include "world.h"

#define STAGE (gWorld.work.iceBase)

// IceBaseState.activePanims, 動かしているパレットアニメの組
enum IceBasePanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_133
  PANIMS_TILESET0_4 = 1 << 1,  // tilesets[0] が 4 番のとき, PANIM_139, PANIM_140, PANIM_141
  PANIMS_TILESET1_2 = 1 << 2,  // tilesets[1] が 2 番のとき, PANIM_136
  PANIMS_TILESET1_1 = 1 << 3,  // tilesets[1] が 1 番のとき, PANIM_134, PANIM_135
  PANIMS_TILESET1_3 = 1 << 4,  // tilesets[1] が 3 番のとき, PANIM_137, PANIM_138
};

static void IceBase_Init(Coords32*);
static void IceBase_Update(Coords32*);
static void IceBase_Draw(Coords32*);
static void IceBase_Exit(Coords32*);

static const MapFunc sIceBaseMapRoutine[4] = {
    IceBase_Init,
    IceBase_Update,
    IceBase_Draw,
    IceBase_Exit,
};

static void IceBase_Init(Coords32* _) {
  STAGE.activePanims = 0;
  return;
}

static void IceBase_Update(Coords32* _) {
  if ((TILESET_ID(0) == ST_ICE_BASE) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_133, 0);
    }
    StepPaletteAnimation(PANIM_133);

  } else if ((STAGE.activePanims & PANIMS_TILESET0_0)) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_133);
  }

  if ((TILESET_ID(0) == ST_ICE_BASE) && (TILESET_IDX(0) == 4)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_4) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_4;
      StartPaletteAnimation(PANIM_139, 0);
      StartPaletteAnimation(PANIM_140, 0);
      StartPaletteAnimation(PANIM_141, 0);
    }
    StepPaletteAnimation(PANIM_139);
    StepPaletteAnimation(PANIM_140);
    StepPaletteAnimation(PANIM_141);

  } else if ((STAGE.activePanims & PANIMS_TILESET0_4)) {
    STAGE.activePanims ^= PANIMS_TILESET0_4;
    RemovePaletteAnimation(PANIM_139);
    RemovePaletteAnimation(PANIM_140);
    RemovePaletteAnimation(PANIM_141);
  }

  if ((TILESET_ID(1) == ST_ICE_BASE) && (TILESET_IDX(1) == 2)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_2) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_2;
      StartPaletteAnimation(PANIM_136, 0);
    }
    StepPaletteAnimation(PANIM_136);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_2)) {
    STAGE.activePanims ^= PANIMS_TILESET1_2;
    RemovePaletteAnimation(PANIM_136);
  }

  if ((TILESET_ID(1) == ST_ICE_BASE) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_134, 0);
      StartPaletteAnimation(PANIM_135, 0);
    }
    StepPaletteAnimation(PANIM_134);
    StepPaletteAnimation(PANIM_135);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_1)) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_134);
    RemovePaletteAnimation(PANIM_135);
  }

  if ((TILESET_ID(1) == ST_ICE_BASE) && (TILESET_IDX(1) == 3)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_3;
      StartPaletteAnimation(PANIM_137, 0);
      StartPaletteAnimation(PANIM_138, 0);
    }
    StepPaletteAnimation(PANIM_137);
    StepPaletteAnimation(PANIM_138);

  } else if ((STAGE.activePanims & PANIMS_TILESET1_3)) {
    STAGE.activePanims ^= PANIMS_TILESET1_3;
    RemovePaletteAnimation(PANIM_137);
    RemovePaletteAnimation(PANIM_138);
  }
}

// 0x08011100
static void IceBase_Draw(Coords32* _) {}

static void IceBase_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_133);
  RemovePaletteAnimation(PANIM_134);
  RemovePaletteAnimation(PANIM_135);
  RemovePaletteAnimation(PANIM_136);
  RemovePaletteAnimation(PANIM_137);
  RemovePaletteAnimation(PANIM_138);
  RemovePaletteAnimation(PANIM_139);
  RemovePaletteAnimation(PANIM_140);
  RemovePaletteAnimation(PANIM_141);
}

static void IceBase_Layer2Update(MapLayer*, const MapDef*);
static void IceBase_Layer2Exit(MapLayer*, const MapDef*);
static void IceBase_Layer3Update(MapLayer*, const MapDef*);
static void IceBase_Layer3Draw(MapLayer*, const MapDef*);
static void IceBase_Layer4Update(MapLayer*, const MapDef*);
static void IceBase_Layer5Update(MapLayer*, const MapDef*);
static void IceBase_Layer5Draw(MapLayer*, const MapDef*);
static void IceBase_Layer6Update(MapLayer*, const MapDef*);

static const MapLayerRoutine sIceBaseLayerRoutine[7] = {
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
             [LAYER_UPDATE] = IceBase_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = IceBase_Layer2Exit,
             },
    [3] =
        {
             [LAYER_UPDATE] = IceBase_Layer3Update,
             [LAYER_DRAW] = IceBase_Layer3Draw,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = IceBase_Layer4Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = IceBase_Layer5Update,
             [LAYER_DRAW] = IceBase_Layer5Draw,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = IceBase_Layer6Update,
             [LAYER_DRAW] = NULL,
             [LAYER_EXIT] = NULL,
             },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// レイヤを最前面の半透明にして, ステージの西側 (x < 5408) にだけ水面を置く
static void IceBase_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) &= 0xFFFC;
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);
    l->phase++;
  }

  if ((l->viewportLeftTopPixel).x < 5408) {
    gWorld.sea = PIXEL(800);
  } else {
    gWorld.sea = PIXEL(10240);
  }
}

// 半透明を切り, 水面をステージより下へ戻す
static void IceBase_Layer2Exit(MapLayer* l, const MapDef* _) {
  gBlendRegBuffer.bldcnt = 0;
  gWorld.sea = PIXEL(10240);
}

static void IceBase_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT256x512;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_ICE_BASE_63), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_ICE_BASE_64), SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->phase++;
  }
}

// BG3 を走査線ごとにずらし, 上から 3 つの帯を違う速さで流す遠景を作る (ラスタースクロール)
// 残差は buf と 0xFFFF0000 (r7/r6), l と x (r9/r8) の入れ替えのみ, Tier A-C は試済 (宣言順と置き場所, 変数の分割, ループの条件の順と項の順 16 通り, 早期 return, i の初期化位置, x の型), 未: Tier D
NON_MATCH static void IceBase_Layer3Draw(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    u16 x;
    s16 y;

    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);

    x = (l->viewportLeftTopPixel).x / 3;
    y = ((l->viewportLeftTopPixel).y - 224) / 3 + 1;
    for (i = 0; (i < DISPLAY_HEIGHT) && (y + i < 140); i++) {
      buf[i] = (y << 16) | x;
    }

    x = (l->viewportLeftTopPixel).x >> 1;
    y = (((l->viewportLeftTopPixel).y - 352) >> 1) + 3;
    for (; (i < DISPLAY_HEIGHT) && (y + i < 144); i++) {
      buf[i] = (144 - i) << 16;
    }
    for (; (i < DISPLAY_HEIGHT) && (y + i <= 224); i++) {
      buf[i] = (y << 16) | x;
    }

    x = ((l->viewportLeftTopPixel).x * 3) >> 2;
    y = ((((l->viewportLeftTopPixel).y - 480) * 3) >> 2) + 5;
    for (; (i < DISPLAY_HEIGHT) && (y + i < 224); i++) {
      buf[i] = (240 - i) << 16;
    }
    for (; i < DISPLAY_HEIGHT; i++) {
      buf[i] = (y << 16) | x;
    }
  }
#else
  INCFUNC("asm/func/IceBase_Layer3Draw.inc");
#endif
}

// カメラが x 7200 を越えると, 背景の基準の位置を切り替える
static void IceBase_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0x80;
    (l->scrollRate).y = 0x100;
    l->phase++;
  }
  if ((l->viewportLeftTopPixel).x < 7200) {
    (l->scrollOffset).x = 3240;
  } else {
    (l->scrollOffset).x = 3720;
  }
}

// 背景の基準の位置をレイヤ 4 と同じく切り替え, パイプラインのアニメの時間を進める
static void IceBase_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0x40;
    (l->scrollRate).y = 0x100;
    l->unk_10 = 0;
    l->phase++;
  }
  if ((l->viewportLeftTopPixel).x < 7200) {
    (l->scrollOffset).x = 4860;
  } else {
    (l->scrollOffset).x = 5580;
  }
  if (++l->unk_10 == 48) {
    l->unk_10 = 0;
  }
}

static void IceBase_Layer5Draw(MapLayer* l, const MapDef* mapDef) {
  LOAD_ANIM_TILES(ANIM_ICE_BASE_PIPELINE, (l->unk_10 >> 3) % 6);
  MapLayer_DrawGeneral(l, mapDef);
}

static void IceBase_Layer6Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
    CpuFastCopy(BGMAP(BG_ICE_BASE_65), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    l->phase++;
  }
}
