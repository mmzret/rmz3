#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette.h"
#include "palette_animation.h"
#include "stage/weil_labo.h"
#include "window.h"
#include "world.h"

#define STAGE (gWorld.work.weilLabo)
#define OMEGA1_DEFEATED (gWorld.state[0])  // オメガ第1形態を倒すとスクリプト (SET_STAGE_STATE(0, 1)) が 1 にし, オメガの部屋を第2形態戦の見た目に替える
#define OMEGA_SHOWN (gWorld.state[1])      // オメガ (Omega1g, OmegaZX) が戦い始めると 1 になり, 倒れて消えると 0 に戻る
#define ELECTRIC_WALL(l, i) (*((l)->work.weilLaboLayer10.electricWalls + (i)))
#define ELECTRIC_CAGE (gWorld.state[2])     // ボスラッシュのヴォルティールがエレクトリックケージで部屋中に電気を流している間 1 になる
#define OMEGA_EVENT_STEP (gWorld.state[3])  // オメガ戦の演出の進み, スクリプト (SET_STAGE_STATE(3, n)) が 1, 2 と進め, オメガゼロが現れると 100 にする

// WeilLaboState.activePanims, 動かしているパレットアニメの組
enum WeilLaboPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき (オメガ第1形態を倒すまで), PANIM_259..262
  PANIMS_TILESET1_1 = 1 << 1,  // tilesets[1] が 1 番のとき, PANIM_263..266
  PANIMS_TILESET1_3 = 1 << 2,  // tilesets[1] が 3 番のとき (オメガ第1形態を倒すまで), PANIM_267, PANIM_268
};

Solid* CreateElectricWall(u8);

static void WeilLabo_Init(Coords32*);
static void WeilLabo_Update(Coords32*);
static void WeilLabo_Draw(Coords32*);
static void WeilLabo_Exit(Coords32*);

static const MapFunc sWeilLaboMapRoutine[4] = {
    WeilLabo_Init,
    WeilLabo_Update,
    WeilLabo_Draw,
    WeilLabo_Exit,
};

static void WeilLabo_Init(Coords32* _) {
  STAGE.activePanims = 0;
  ELECTRIC_CAGE = 0;
  OMEGA_EVENT_STEP = 0;
  OMEGA1_DEFEATED = 0;
  OMEGA_SHOWN = 0;
  STAGE.omega1g = NULL;
  STAGE.omega1gCoord.x = PIXEL(7632);
  STAGE.omega1gCoord.y = PIXEL(1360);
  STAGE.omegaZX = NULL;
  STAGE.omegaZXCoordPtr = NULL;
  STAGE.omegaZXLagPtr = NULL;
  STAGE.omegaZXCoord.x = PIXEL(7632);
  STAGE.omegaZXCoord.y = PIXEL(1360);
  STAGE.omegaZXLag.x = PIXEL(7632);
  STAGE.omegaZXLag.y = PIXEL(1360);
  STAGE.frameCounter = 0;
}

static void WeilLabo_Update(Coords32* _) {
  if ((TILESET_ID(0) == ST_WEILS_LABO) && (TILESET_IDX(0) == 0) && !OMEGA1_DEFEATED) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_259, 0);
      StartPaletteAnimation(PANIM_260, 0);
      StartPaletteAnimation(PANIM_261, 0);
      StartPaletteAnimation(PANIM_262, 0);
    }
    StepPaletteAnimation(PANIM_259);
    StepPaletteAnimation(PANIM_260);
    StepPaletteAnimation(PANIM_261);
    StepPaletteAnimation(PANIM_262);
  } else if (STAGE.activePanims & PANIMS_TILESET0_0) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_259);
    RemovePaletteAnimation(PANIM_260);
    RemovePaletteAnimation(PANIM_261);
    RemovePaletteAnimation(PANIM_262);
  }

  if ((TILESET_ID(1) == ST_WEILS_LABO) && (TILESET_IDX(1) == 1)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_1) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_1;
      StartPaletteAnimation(PANIM_263, 0);
      StartPaletteAnimation(PANIM_264, 0);
      StartPaletteAnimation(PANIM_265, 0);
      StartPaletteAnimation(PANIM_266, 0);
    }
    StepPaletteAnimation(PANIM_263);
    StepPaletteAnimation(PANIM_264);
    StepPaletteAnimation(PANIM_265);
    StepPaletteAnimation(PANIM_266);
  } else if (STAGE.activePanims & PANIMS_TILESET1_1) {
    STAGE.activePanims ^= PANIMS_TILESET1_1;
    RemovePaletteAnimation(PANIM_263);
    RemovePaletteAnimation(PANIM_264);
    RemovePaletteAnimation(PANIM_265);
    RemovePaletteAnimation(PANIM_266);
  }

  if ((TILESET_ID(1) == ST_WEILS_LABO) && (TILESET_IDX(1) == 3) && !OMEGA1_DEFEATED) {
    if ((STAGE.activePanims & PANIMS_TILESET1_3) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_3;
      StartPaletteAnimation(PANIM_267, 0);
      StartPaletteAnimation(PANIM_268, 0);
    }
    StepPaletteAnimation(PANIM_267);
    StepPaletteAnimation(PANIM_268);
  } else if (STAGE.activePanims & PANIMS_TILESET1_3) {
    STAGE.activePanims ^= PANIMS_TILESET1_3;
    RemovePaletteAnimation(PANIM_267);
    RemovePaletteAnimation(PANIM_268);
  }

  STAGE.frameCounter++;
}

static void WeilLabo_Draw(Coords32* _) { return; }

static void WeilLabo_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_259);
  RemovePaletteAnimation(PANIM_260);
  RemovePaletteAnimation(PANIM_261);
  RemovePaletteAnimation(PANIM_262);
  RemovePaletteAnimation(PANIM_263);
  RemovePaletteAnimation(PANIM_264);
  RemovePaletteAnimation(PANIM_265);
  RemovePaletteAnimation(PANIM_266);
  RemovePaletteAnimation(PANIM_267);
  RemovePaletteAnimation(PANIM_268);
  RemovePaletteAnimation(PANIM_269);
  RemovePaletteAnimation(PANIM_270);
}

static void WeilLabo_Layer2Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer2Exit(MapLayer*, const MapDef*);
static void WeilLabo_Layer3Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer4Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer5Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer5Draw(MapLayer*, const MapDef*);
static void WeilLabo_Layer6Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer7Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer7Draw(MapLayer*, const MapDef*);
static void WeilLabo_Layer8Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer8Draw(MapLayer*, const MapDef*);
static void WeilLabo_Layer8Exit(MapLayer*, const MapDef*);
static void WeilLabo_Layer9Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer9Draw(MapLayer*, const MapDef*);
static void WeilLabo_Layer10Update(MapLayer*, const MapDef*);
static void WeilLabo_Layer10Draw(MapLayer*, const MapDef*);
static void WeilLabo_Layer10Exit(MapLayer*, const MapDef*);

static const MapLayerRoutine sWeilLaboLayerRoutine[11] = {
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
             [LAYER_UPDATE] = WeilLabo_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = WeilLabo_Layer2Exit,
             },
    [3] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer4Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer5Update,
             [LAYER_DRAW] = WeilLabo_Layer5Draw,
             [LAYER_EXIT] = NULL,
             },
    [6] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer6Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [7] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer7Update,
             [LAYER_DRAW] = WeilLabo_Layer7Draw,
             [LAYER_EXIT] = NULL,
             },
    [8] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer8Update,
             [LAYER_DRAW] = WeilLabo_Layer8Draw,
             [LAYER_EXIT] = WeilLabo_Layer8Exit,
             },
    [9] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer9Update,
             [LAYER_DRAW] = WeilLabo_Layer9Draw,
             [LAYER_EXIT] = NULL,
             },
    [10] =
        {
             [LAYER_UPDATE] = WeilLabo_Layer10Update,
             [LAYER_DRAW] = WeilLabo_Layer10Draw,
             [LAYER_EXIT] = WeilLabo_Layer10Exit,
             },
};

// 0x080152BC
static void WeilLabo_Layer2Update(MapLayer* l, const MapDef* _) {
  register u16 tmp asm("r1");
  register s32 sin asm("r1");
  register s32 scy asm("r0");

  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) &= 0xFFFC;
    SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(1);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(4, 12);
    gWorld.sea = PIXEL(832);
    StartPaletteAnimation(PANIM_234, 192);
    l->unk_10 = 0;
    l->phase++;
  }

  l->unk_10++;
  tmp = SIN(l->unk_10);
  sin = ((s32)tmp << 16) >> 22;
  scy = -27 - sin;
  (l->scrollOffset).y = scy;
  StepPaletteAnimation(PANIM_234);
}

// 0x0801534C
static void WeilLabo_Layer2Exit(MapLayer* l, const MapDef* _) {
  RemovePaletteAnimation(PANIM_234);
  gBlendRegBuffer.bldcnt = 0;
  gWorld.sea = MAX_Y;
}

// 0x08015378
static void WeilLabo_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0;
    (l->scrollRate).y = 0;
    l->phase++;
  }
}

// 0x08015390
static void WeilLabo_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0xC0;
    (l->scrollRate).y = 0xC0;
    if ((l->viewportLeftTopPixel).x < 5760) {
      (l->scrollOffset).x = 840;
    } else {
      (l->scrollOffset).x = 1500;
    }
    (l->scrollOffset).y = 40;
    l->phase++;
  }
}

static void WeilLabo_Layer5Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    l->unk_10 = 0;
    l->phase++;
  }
  l->unk_10++;
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

// 画面の 16 から 95 ライン目だけ BG を走査線ごとに波打たせる (ラスタースクロール)
static void WeilLabo_Layer5Draw(MapLayer* l, const MapDef* mapDef) {
  const u16 n = l->bg;
  u16 x, y;
  u32* buf;
  s32 i;

  MapLayer_DrawGeneral(l, mapDef);
  x = SHADOW_BGHOFS(n >> 4);
  y = SHADOW_BGVOFS(n >> 4) + 2;
  buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);
    for (i = 0; i < 16; i++) {
      buf[i] = *(u32*)&gVideoRegBuffer.bgofs[n >> 4];
    }
    for (; i < 96; i++) {
      u32* dst = &buf[i];
      s32 dy = ((SIN(l->unk_10 * 3) * 3 + SIN((y + i * 8 + l->unk_10 * 4) * 2) * 2) >> 8) + 4;
      *dst = ((dy + y) << 16) | ((x + (s16)(SIN(l->unk_10 + i * 2) / 19)) & 0xFFFF);
    }
    for (; i < DISPLAY_HEIGHT; i++) {
      buf[i] = *(u32*)&gVideoRegBuffer.bgofs[n >> 4];
    }
  }
}

// オメガゼロが現れるまでは背景を縦に 320 ドットずらしておく
static void WeilLabo_Layer6Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(1);
    (l->scrollOffset).y = -320;
    l->phase++;
  }
  if (OMEGA_EVENT_STEP >= 100) {
    (l->scrollOffset).y = 0;
  }
}

// オメガの部屋の背景: 演出に合わせてパレットを光らせてチャンクを差し替え, 第1形態を倒したら第2形態戦の背景に替えて縦に流す
static void WeilLabo_Layer7Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  switch (l->phase) {
    case 0: {
      if (!OMEGA1_DEFEATED) {
        break;
      }
      l->phase = 1;
      FALLTHROUGH;
    }
    case 1: {
      SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(3) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC);
      SET_SHADOW_BGOFS(n >> 4, 0, 0);
      CpuFastCopy(BGMAP(BG_WEIL_LABO_76), gWorld.bgmap, BG_SCREEN_SIZE);
      LoadGraphic(TILESET_GRAPHIC(ST_WEILS_LABO, 4), (void*)BG_CHAR_OFFSET(1));
      LoadPalette(TILESET_PALETTE(ST_WEILS_LABO, 4), 0);
      LoadGraphic(TILESET_GRAPHIC(ST_WEILS_LABO, 5), (void*)BG_CHAR_OFFSET(1));
      LoadPalette(TILESET_PALETTE(ST_WEILS_LABO, 5), 0);
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      SHADOW_BGVOFS(n >> 4) += 4;
      break;
    }
  }

  switch (l->unk_0f) {
    case 0: {
      if (!OMEGA_EVENT_STEP) {
        break;
      }
      StartPaletteAnimation(PANIM_269, 0);
      l->unk_0f++;
      FALLTHROUGH;
    }
    case 1: {
      if ((u8)StepPaletteAnimation(PANIM_269) == ANIM_NEXT_GOTO) {
        l->unk_0f++;
      }
      break;
    }
    case 2: {
      RemovePaletteAnimation(PANIM_269);
      StartPaletteAnimation(PANIM_270, 0);
      l->unk_0f++;
      FALLTHROUGH;
    }
    case 3: {
      StepPaletteAnimation(PANIM_270);
      if (OMEGA_EVENT_STEP == 1) {
        break;
      }
      LoadChunk(31, 8, 96);
      l->unk_0f++;
      FALLTHROUGH;
    }
    case 4: {
      if (!OMEGA1_DEFEATED) {
        StepPaletteAnimation(PANIM_270);
      } else {
        RemovePaletteAnimation(PANIM_270);
        l->unk_0f++;
      }
      break;
    }
  }
}

// オメガ第1形態を倒した後は第2形態戦の背景を出し, ワールドに戻ったときに読み直す
static void WeilLabo_Layer7Draw(MapLayer* l, const MapDef* mapDef) {
  if (!OMEGA1_DEFEATED) {
    MapLayer_DrawGeneral(l, mapDef);
  } else if (gWorld.map.reload_graphic) {
    CpuFastCopy(BGMAP(BG_WEIL_LABO_76), gWorld.bgmap, BG_SCREEN_SIZE);
    LoadGraphic(TILESET_GRAPHIC(ST_WEILS_LABO, 4), (void*)BG_CHAR_OFFSET(1));
    LoadPalette(TILESET_PALETTE(ST_WEILS_LABO, 4), 0);
    LoadGraphic(TILESET_GRAPHIC(ST_WEILS_LABO, 5), (void*)BG_CHAR_OFFSET(1));
    LoadPalette(TILESET_PALETTE(ST_WEILS_LABO, 5), 0);
  }
}

// オメガ第1形態を描く BG を用意し, 第1形態を倒したら第2形態の絵に描き替える
static void WeilLabo_Layer8Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  switch (l->phase) {
    case 0: {
      SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
      SET_SHADOW_BGOFS(n >> 4, 0, 0);
      RequestVRAMFill(0, (void*)SCREEN_BASE(n >> 4), BG_SCREEN_SIZE * 2);
      l->work.weilLaboLayer8.omegaShown = OMEGA_SHOWN;
      l->work.weilLaboLayer8.win1On = FALSE;
      l->phase++;
      FALLTHROUGH;
    }
    case 1: {
      if (!OMEGA1_DEFEATED) {
        break;
      }
      l->phase++;
      FALLTHROUGH;
    }
    case 2: {
      SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
      SET_SHADOW_BGOFS(n >> 4, 0, 0);
      MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
      Bg_LoadMap(n, gBgMapOffsets, BG_WEIL_LABO_74, 0, 0);
      l->phase++;
      break;
    }
  }
}

// オメガ (第1形態, 倒した後は第2形態) を BG に描いて位置に合わせてずらし, 画面の上にはみ出す間はウィンドウ 1 で上側を隠す
// 残差は n と &l->work (l + 0x68) のレジスタ (r7/r8) の入れ替わりとそれに伴う 1 命令のみ
// Tier A-C は試済 (部屋の上端 1280 基準の y を (s16) で切る, SHADOW_BGVOFS(n >> 4) = vofs = ... を各分岐に, static inline, work へのポインタの局所変数とその置き場所), 未: Tier C の残り
NON_MATCH static void WeilLabo_Layer8Draw(MapLayer* l, const MapDef* _) {
#ifdef NONMATCHING_C
  const u16 n = l->bg;
  u16 vofs;

  if (!OMEGA1_DEFEATED) {
    if (gWorld.map.reload_graphic || (l->work.weilLaboLayer8.omegaShown != OMEGA_SHOWN)) {
      if (OMEGA_SHOWN == 1) {
        RequestBgMapTransfer(BGMAP(BG_WEIL_LABO_73), (void*)SCREEN_BASE(n >> 4), 1216);
      } else {
        RequestBgMapTransfer(BGMAP(BG_WEIL_LABO_72), (void*)SCREEN_BASE(n >> 4), 1216);
      }
      RequestVRAMFill(0, (void*)SCREEN_BASE(n >> 4), BG_SCREEN_SIZE * 2);
      l->work.weilLaboLayer8.omegaShown = OMEGA_SHOWN;
    }
    if (STAGE.omega1g != NULL) {
      STAGE.omega1gCoord.x = (STAGE.omega1g->pos).x;
      STAGE.omega1gCoord.y = (STAGE.omega1g->pos).y;
      if (gWhitePaintFlags[STAGE.omega1g->invincibleID >> 5] & (1 << (STAGE.omega1g->invincibleID & 0x1F))) {
        gPaletteManager.unk_404 = 0x120;
        gPaletteManager.unk_406 = 0x20;
      }
    }
    SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x - (STAGE.omega1gCoord.x >> 8) + 48 + ((l->viewportOffset).x >> 8);
    SHADOW_BGVOFS(n >> 4) = vofs = (l->viewportLeftTopPixel).y - (s16)(((STAGE.omega1gCoord.y - PIXEL(1280)) >> 8) + 1280) + (((l->viewportOffset).y >> 8) + 144);
  } else {
    if (gWorld.map.reload_graphic) {
      MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
      Bg_LoadMap(n, gBgMapOffsets, BG_WEIL_LABO_74, 0, 0);
    }
    if (STAGE.omegaZX != NULL) {
      STAGE.omegaZXCoord.x = STAGE.omegaZXCoordPtr->x;
      STAGE.omegaZXCoord.y = STAGE.omegaZXCoordPtr->y;
      if (gWhitePaintFlags[STAGE.omegaZX->invincibleID >> 5] & (1 << (STAGE.omegaZX->invincibleID & 0x1F))) {
        gPaletteManager.unk_404 = 0x40;
        gPaletteManager.unk_406 = 0x40;
      }
    }
    SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x - (STAGE.omegaZXCoord.x >> 8) + 80 + ((l->viewportOffset).x >> 8);
    SHADOW_BGVOFS(n >> 4) = vofs = (l->viewportLeftTopPixel).y - (s16)(((STAGE.omegaZXCoord.y - PIXEL(1280)) >> 8) + 1280) + (((l->viewportOffset).y >> 8) + 128);
  }

  if (OMEGA_SHOWN && ((s16)vofs > -160)) {
    gVideoRegBuffer.dispcnt |= (n << 8);
    if ((s16)vofs < -32) {
      if (!l->work.weilLaboLayer8.win1On) {
        gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
        gWindowRegBuffer.winin[1] = 0xFF;
        gWindowRegBuffer.winin[2] |= 0xE;
        gWindowRegBuffer.winH.half[1] = 0xFF;
        gWindowRegBuffer.winin[1] &= !OMEGA1_DEFEATED ? 0xFB : 0xF3;
        l->work.weilLaboLayer8.win1On = TRUE;
      }
      gWindowRegBuffer.winV.half[1] = (-(s16)vofs) & 0xFF;
    } else if (l->work.weilLaboLayer8.win1On) {
      gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
      gWindowRegBuffer.winin[2] |= 0xE;
      l->work.weilLaboLayer8.win1On = FALSE;
    }
  } else {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
    if (l->work.weilLaboLayer8.win1On) {
      gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
      gWindowRegBuffer.winin[2] |= 0xE;
      l->work.weilLaboLayer8.win1On = FALSE;
    }
  }
#else
  INCFUNC("asm/func/WeilLabo_Layer8Draw.inc");
#endif
}

static void WeilLabo_Layer8Exit(MapLayer* l, const MapDef* _) {
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xE;
}

// オメガ第1形態を倒したら, オメガ第2形態を描く BG を用意する
static void WeilLabo_Layer9Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  switch (l->phase) {
    case 0: {
      if (!OMEGA1_DEFEATED) {
        break;
      }
      l->phase = 1;
      FALLTHROUGH;
    }
    case 1: {
      SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
      SET_SHADOW_BGOFS(n >> 4, 0, 0);
      MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
      Bg_LoadMap(n, gBgMapOffsets, BG_WEIL_LABO_75, 0, 0);
      l->phase++;
      break;
    }
    case 2: {
      break;
    }
  }
}

// オメガ第1形態を倒した後はオメガ第2形態を BG に描き, d の位置に合わせて BG をずらす
static void WeilLabo_Layer9Draw(MapLayer* l, const MapDef* mapDef) {
  const u16 n = l->bg;
  u16 vofs;
  if (!OMEGA1_DEFEATED) {
    MapLayer_DrawGeneral(l, mapDef);
    return;
  }

  if (gWorld.map.reload_graphic) {
    MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
    Bg_LoadMap(n, gBgMapOffsets, BG_WEIL_LABO_75, 0, 0);
  }
  if (STAGE.omegaZX != NULL) {
    STAGE.omegaZXLag.x = STAGE.omegaZXLagPtr->x;
    STAGE.omegaZXLag.y = STAGE.omegaZXLagPtr->y;
  }
  SHADOW_BGHOFS(n >> 4) = (l->viewportLeftTopPixel).x - (STAGE.omegaZXLag.x >> 8) + 224 + ((l->viewportOffset).x >> 8);
  SHADOW_BGVOFS(n >> 4) = vofs = (l->viewportLeftTopPixel).y - (s16)(((STAGE.omegaZXLag.y - PIXEL(1280)) >> 8) + 1280) + (((l->viewportOffset).y >> 8) + 112);
  if (OMEGA_SHOWN && ((s16)vofs > -160)) {
    gVideoRegBuffer.dispcnt |= (n << 8);
  } else {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
  }
}

// エレクトリックケージの間は部屋の壁と天井と床に電気を流し, 電気の明滅に合わせて半透明の濃さを変える
static void WeilLabo_Layer10Update(MapLayer* l, const MapDef* _) {
  s32 i;
  if (l->phase == 0) {
    const u16 n = l->bg;
    for (i = 0; i < 4; i++) {
      ELECTRIC_WALL(l, i) = NULL;
    }
    SHADOW_BGCNT(n >> 4) = (SHADOW_BGCNT(n >> 4) & 0xFFFC) | BGCNT_PRIORITY(2);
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
    if ((l->unk_10 & 1) && (RANDOM(gRng) & 1)) {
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
static void WeilLabo_Layer10Draw(MapLayer* l, const MapDef* mapDef) {
  if (!ELECTRIC_CAGE) {
    LOAD_ANIM_TILES(ANIM_ELECCAGE2, 0);
  } else {
    LOAD_ANIM_TILES(ANIM_ELECCAGE2, 1 + ((l->unk_10 >> 2) & 3));
  }
  MapLayer_DrawGeneral(l, mapDef);
}

static void WeilLabo_Layer10Exit(MapLayer* l, const MapDef* _) {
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

// オメガ第1形態 (Omega1g) が自分を登録する
void WeilLabo_SetOmega1g(Boss* p) { STAGE.omega1g = p; }

// オメガ第2形態 (OmegaZX) が自分と, 背景に写す 2 つの位置を登録する
void WeilLabo_SetOmegaZX(Boss* p, const Coords32* coord, const Coords32* lag) {
  STAGE.omegaZX = p;
  STAGE.omegaZXCoordPtr = coord;
  STAGE.omegaZXLagPtr = lag;
}

#undef STAGE
