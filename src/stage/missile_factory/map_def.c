#include "bg.h"
#include "blend.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/tileset.h"
#include "intr.h"
#include "memory.h"
#include "palette.h"
#include "palette_animation.h"
#include "progress.h"
#include "quake.h"
#include "stagerun.h"
#include "world.h"

#define STAGE (gWorld.work.missile)

#define EVENT_STEP (gWorld.state[0])                                                              // 演出の進み, スクリプト (SET_STAGE_STATE(0, n)) が 1 から 4 まで進め, 区画の扉が閉まると Layer6Update が 4 + 区画の番号にし, 区画を抜けると 4 に戻す
#define CUR_AREA (gWorld.state[1])                                                                // いる区画の番号 (1..3), 区画の外では 0 (update.c が書く), 落ちる場面の間は Layer6Update が 8 にする
#define NEXT_SCREEN(m) ((u8*)SCREEN_ADDR(m) + ((SHADOW_BGHOFS(m) & 0x100) ? 0 : BG_SCREEN_SIZE))  // 横に 512 ドットある BG で, 次に画面に入ってくる側の半面のマップ
#define OMEGA_SHOWN (gWorld.state[2])                                                             // オメガ (ACTOR_MISSILE_FACTORY_OMEGA) が出ると 1 になり, レイヤ 8 にオメガを出す

// MissileFactoryState.activePanims, 動かしているパレットアニメの組
enum MissileFactoryPanims {
  PANIMS_TILESET0_0 = 1 << 0,  // tilesets[0] が 0 番のとき, PANIM_211, PANIM_212
  PANIMS_TILESET1_4 = 1 << 1,  // tilesets[1] が 4 番のとき, PANIM_209
  PANIMS_TILESET0_5 = 1 << 2,  // tilesets[0] が 5 番のとき, PANIM_210
};

static const TileShift sTileShift;

static void MissileFactory_Init(Coords32*);
static void MissileFactory_Update(Coords32*);
static void MissileFactory_Draw(Coords32*);
static void MissileFactory_Exit(Coords32*);

static const MapFunc sMissileFactoryMapRoutine[4] = {
    MissileFactory_Init,
    MissileFactory_Update,
    MissileFactory_Draw,
    MissileFactory_Exit,
};

static void MissileFactory_Init(Coords32* _) {
  EVENT_STEP = 0;
  STAGE.activePanims = 0;
  STAGE.unk_001 = 0;
  STAGE.unk_002 = 0;
  STAGE.unk_003 = 0;
  STAGE.unk_008 = 0;
  STAGE.frame = 0;
  STAGE.omega = NULL;
  STAGE.omegaCoord.x = PIXEL(7200);
  STAGE.omegaCoord.y = PIXEL(288);
  OMEGA_SHOWN = 0;
  ShiftTiles(0xFF, 100, &sTileShift);
}

static void MissileFactory_Update(Coords32* c) {
  STAGE.frame++;

  if ((TILESET_ID(0) == ST_MISSILE_FACTORY) && (TILESET_IDX(0) == 0)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_0) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_0;
      StartPaletteAnimation(PANIM_211, 0);
      StartPaletteAnimation(PANIM_212, 0);
      STAGE.unk_001 = 0;
    }
    StepPaletteAnimation(PANIM_211);
    StepPaletteAnimation(PANIM_212);
    STAGE.unk_001++;
    if (STAGE.unk_001 == 20) {
      STAGE.unk_001 = 0;
    }

  } else if (STAGE.activePanims & PANIMS_TILESET0_0) {
    STAGE.activePanims ^= PANIMS_TILESET0_0;
    RemovePaletteAnimation(PANIM_211);
    RemovePaletteAnimation(PANIM_212);
  }

  if ((TILESET_ID(1) == ST_MISSILE_FACTORY) && (TILESET_IDX(1) == 4)) {
    if ((STAGE.activePanims & PANIMS_TILESET1_4) == 0) {
      STAGE.activePanims |= PANIMS_TILESET1_4;
      StartPaletteAnimation(PANIM_209, 0);
    }
    StepPaletteAnimation(PANIM_209);

  } else if (STAGE.activePanims & PANIMS_TILESET1_4) {
    STAGE.activePanims ^= PANIMS_TILESET1_4;
    RemovePaletteAnimation(PANIM_209);
  }

  if ((TILESET_ID(0) == ST_MISSILE_FACTORY) && (TILESET_IDX(0) == 5)) {
    if ((STAGE.activePanims & PANIMS_TILESET0_5) == 0) {
      STAGE.activePanims |= PANIMS_TILESET0_5;
      StartPaletteAnimation(PANIM_210, 0);
    }
    StepPaletteAnimation(PANIM_210);

  } else if (STAGE.activePanims & PANIMS_TILESET0_5) {
    STAGE.activePanims ^= PANIMS_TILESET0_5;
    RemovePaletteAnimation(PANIM_210);
  }

  if ((TILESET_ID(1) == ST_MISSILE_FACTORY) && (TILESET_IDX(1) == 1)) {
    if (c->y >= PIXEL(960)) {
      STAGE.unk_002++;
      if (STAGE.unk_002 == 16) {
        STAGE.unk_002 = 0;
      }
    } else {
      STAGE.unk_002--;
      if (STAGE.unk_002 < 0) {
        STAGE.unk_002 = 15;
      }
    }
  }

  if ((TILESET_ID(0) == ST_MISSILE_FACTORY) && (TILESET_IDX(0) == 3)) {
    STAGE.unk_003++;
    if (STAGE.unk_003 == 32) {
      STAGE.unk_003 = 0;
    }
  }

  if ((TILESET_ID(1) == ST_MISSILE_FACTORY) && (TILESET_IDX(1) == 6)) {
    STAGE.unk_008++;
    if (STAGE.unk_008 == 60) {
      STAGE.unk_008 = 0;
    }
  }

  if (((c->x >= PIXEL(1200)) && (c->x <= PIXEL(1680))) && (c->y >= PIXEL(640)) && (c->y <= PIXEL(1440))) {
    if (!isSoundPlaying(SE_UNK_10b)) {
      PlaySound(SE_UNK_10b);
    }
    SetStageNoiseVolume(SE_UNK_10b);
  } else {
    if (isSoundPlaying(SE_UNK_10b)) {
      StopSound(SE_UNK_10b);
    }
  }
}

static void MissileFactory_Draw(Coords32* _) {
  if ((TILESET_ID(0) == ST_MISSILE_FACTORY) && (TILESET_IDX(0) == 0)) {
    LOAD_ANIM_TILES(ANIM_MISSILE_CONSOLE, STAGE.unk_001 / 5);
  }
  if ((TILESET_ID(1) == ST_MISSILE_FACTORY) && (TILESET_IDX(1) == 1)) {
    LOAD_ANIM_TILES(ANIM_MISSILE_CONVEYOR, STAGE.unk_002 >> 1);
  }
  if ((TILESET_ID(0) == ST_MISSILE_FACTORY) && (TILESET_IDX(0) == 3)) {
    LOAD_ANIM_TILES(ANIM_BEACON_LIGHT, STAGE.unk_003 >> 2);
  }
  if ((TILESET_ID(1) == ST_MISSILE_FACTORY) && (TILESET_IDX(1) == 6)) {
    LOAD_ANIM_TILES(ANIM_BUILDING_SMOKE, STAGE.unk_008 / 12);
  }
}

static void MissileFactory_Exit(Coords32* _) {
  RemovePaletteAnimation(PANIM_207);
  RemovePaletteAnimation(PANIM_208);
  RemovePaletteAnimation(PANIM_209);
  RemovePaletteAnimation(PANIM_210);
  RemovePaletteAnimation(PANIM_211);
  RemovePaletteAnimation(PANIM_212);
}

static void MissileFactory_Layer2Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer3Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer4Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer4Draw(MapLayer*, const MapDef*);
static void MissileFactory_Layer5Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer5Draw(MapLayer*, const MapDef*);
static void MissileFactory_Layer5Exit(MapLayer*, const MapDef*);
static void MissileFactory_Layer6Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer6Exit(MapLayer*, const MapDef*);
static void MissileFactory_Layer7Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer7Draw(MapLayer*, const MapDef*);
static void MissileFactory_Layer8Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer8Draw(MapLayer*, const MapDef*);
static void MissileFactory_Layer9Update(MapLayer*, const MapDef*);
static void MissileFactory_Layer10Update(MapLayer*, const MapDef*);

static const MapLayerRoutine sMissileFactoryLayerRoutine[11] = {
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
             [LAYER_UPDATE] = MissileFactory_Layer2Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [3] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer3Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [4] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer4Update,
             [LAYER_DRAW] = MissileFactory_Layer4Draw,
             [LAYER_EXIT] = NULL,
             },
    [5] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer5Update,
             [LAYER_DRAW] = MissileFactory_Layer5Draw,
             [LAYER_EXIT] = MissileFactory_Layer5Exit,
             },
    [6] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer6Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = MissileFactory_Layer6Exit,
             },
    [7] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer7Update,
             [LAYER_DRAW] = MissileFactory_Layer7Draw,
             [LAYER_EXIT] = NULL,
             },
    [8] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer8Update,
             [LAYER_DRAW] = MissileFactory_Layer8Draw,
             [LAYER_EXIT] = NULL,
             },
    [9] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer9Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
    [10] =
        {
             [LAYER_UPDATE] = MissileFactory_Layer10Update,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

// 0x0800E8B8
static void MissileFactory_Layer2Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    if ((l->viewportLeftTopPixel).y > 1680) {
      (l->scrollRate).x = 0xc0;
      (l->scrollRate).y = 0xc0;
      (l->scrollOffset).x = 0x3c;
      (l->scrollOffset).y = 0x1e0;
    } else {
      if ((l->viewportLeftTopPixel).x < 1920) {
        (l->scrollRate).x = 0xe0;
        (l->scrollRate).y = 0xe0;
        (l->scrollOffset).x = 0xd2;
        (l->scrollOffset).y = 0x3c;
        if (FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE)) (l->scrollOffset).x = 0x672;
      } else {
        (l->scrollRate).x = 0x100;
        (l->scrollRate).y = 0x100;
        (l->scrollOffset).x = 0x780;
        (l->scrollOffset).y = 0;
      }
    }

    (l->work).missile.scrollTimer = 0;
    (l->work).missile.c.x = PIXEL(1920);
    (l->work).missile.c.y = 0;
    l->phase++;
  }

  if (EVENT_STEP != 0) {
    (l->work).missile.scrollTimer += 4;
    if ((l->work).missile.scrollTimer > 0x700) {
      (l->work).missile.scrollTimer = 0x700;
    }
    (l->work).missile.c.x -= (l->work).missile.scrollTimer;
    (l->work).missile.c.y += (l->work).missile.scrollTimer;
    (l->scrollOffset).x = (l->work).missile.c.x >> 8;
    (l->scrollOffset).y = (l->work).missile.c.y >> 8;
  }
}

// 0x0800E974
static void MissileFactory_Layer3Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    if ((l->viewportLeftTopPixel).y > 1680) {
      (l->scrollRate).x = 0x80;
      (l->scrollRate).y = 0x80;
      (l->scrollOffset).x = 0x78;
      (l->scrollOffset).y = 0x3C0;
    } else {
      if ((l->viewportLeftTopPixel).x < 1920) {
        (l->scrollRate).x = 0x20;
        (l->scrollRate).y = 0x20;
        (l->scrollOffset).x = 0x276;
        (l->scrollOffset).y = 0x4EC;
      } else {
        (l->scrollRate).x = 0x100;
        (l->scrollRate).y = 0x0;
        (l->scrollOffset).x = 0x0;
        (l->scrollOffset).y = 0xA0;
      }
    }
    l->phase++;
  }
}

// 0x0800E9D4
static void MissileFactory_Layer4Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = l->prio | l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_81), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_82), SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->unk_10 = 0;
    l->phase++;
  }
  l->unk_10 += 0x10;
}

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"

static const TileShift sTileShift = {x : 255, y : 20, width : 135, height : 20};  // 0x0833ECE4

// clang-format off
static const Rect sAreaColliderRects[6] = {
  { PIXEL(0), PIXEL(0), -PIXEL(16),  PIXEL(16) },
  { PIXEL(0), PIXEL(0),  PIXEL(112), PIXEL(16) },
  { PIXEL(0), PIXEL(0), -PIXEL(80),  PIXEL(16) },
  { PIXEL(0), PIXEL(0),  PIXEL(16), -PIXEL(96) },
  { PIXEL(0), PIXEL(0),  PIXEL(80),  PIXEL(16) },
  { PIXEL(0), PIXEL(0),  PIXEL(16),  PIXEL(48) },
};
// clang-format on

// レイヤ 5 と一緒に動く当たり判定の 1 つ分
typedef struct AreaCollider {
  Coords32 c;   // 0x00, 当たり判定の位置 (レイヤ 5 が動いていないとき)
  s32 rect;     // 0x08, 当たり判定の大きさ, sAreaColliderRects の添字
  bool32 more;  // 0x0C, 後ろにまだ続くか
} AreaCollider;
static_assert(sizeof(AreaCollider) == 16);

// clang-format off
// 区画 1
static const AreaCollider sArea1Colliders[3] = {
    {{PIXEL(4680), PIXEL(1592)}, 0, TRUE},
    {{PIXEL(4664), PIXEL(1704)}, 1, TRUE},
    {{PIXEL(4680), PIXEL(1816)}, 0, FALSE},
};

// 区画 2
static const AreaCollider sArea2Colliders[4] = {
    {{PIXEL(5400), PIXEL(1592)}, 0, TRUE},
    {{PIXEL(5368), PIXEL(1656)}, 2, TRUE},
    {{PIXEL(5368), PIXEL(1752)}, 2, TRUE},
    {{PIXEL(5400), PIXEL(1816)}, 0, FALSE},
};

// 区画 3
static const AreaCollider sArea3Colliders[5] = {
    {{PIXEL(6120), PIXEL(1592)}, 0, TRUE},
    {{PIXEL(6056), PIXEL(1688)}, 3, TRUE},
    {{PIXEL(6104), PIXEL(1688)}, 4, TRUE},
    {{PIXEL(6136), PIXEL(1784)}, 5, TRUE},
    {{PIXEL(6120), PIXEL(1816)}, 0, FALSE},
};
// clang-format on

static const TileShift sTileShifts1[4] = {
    {x : 255, y : 50, width : 135, height : 30},
    {x : 195, y : 70, width : 10,  height : 10},
    {x : 195, y : 80, width : 10,  height : 10},
    {x : 195, y : 90, width : 10,  height : 10},
};

static const TileShift sTileShifts2[4] = {
    {x : 195, y : 100, width : 10, height : 10},
    {x : 195, y : 100, width : 10, height : 10},
    {x : 195, y : 110, width : 10, height : 10},
    {x : 195, y : 120, width : 10, height : 10},
};

static const TileShift sTileShifts3[4] = {
    {x : 195, y : 100, width : 5, height : 10},
    {x : 195, y : 100, width : 5, height : 10},
    {x : 195, y : 110, width : 5, height : 10},
    {x : 195, y : 120, width : 5, height : 10},
};

// BG3 を走査線の帯ごとに違う速さで横へ流し, 縦はカメラに合わせる (ラスタースクロール)
static void MissileFactory_Layer4Draw(MapLayer* l, const MapDef* _) {
  u16 x = (l->viewportLeftTopPixel).x + l->unk_10;
  u16 y = ((l->viewportLeftTopPixel).y - 1440) / 12;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);
    for (i = 0; y + i < 80; i++) {
      buf[i] = (y << 16) | (x >> 6);
    }
    for (; y + i < 88; i++) {
      buf[i] = (y << 16) | (x >> 5);
    }
    for (; y + i < 112; i++) {
      buf[i] = (y << 16) | (x >> 3);
    }
    for (; i < DISPLAY_HEIGHT; i++) {
      buf[i] = (y << 16) | (x >> 2);
    }
  }
}

// レイヤ 5 を場面ごとに動かす: 落ちる前は半透明の模様を横に流し, 落ちる場面では地形のチャンクを消してレイヤを流し去り, 落ちた後は区画ごとの当たり判定をレイヤに付けて区画が閉まると流し去る
// 残差は phase 1 の unk_0f == 2 で BG マップ 85/86 を写すところだけ (命令数は同じ), 原典はコピー元を「86 を置いてから 85 に差し替える」形で組み, コピー先は VRAM | base (orrs) で作る, Tier A-C は試済 (三項演算子の向きと置き場所, u16 の一時変数, if/else, MemCopy32), 未: Tier D
NON_MATCH static void MissileFactory_Layer5Update(MapLayer* l, const MapDef* mapDef) {
#ifdef NONMATCHING_C
  const u16 n = l->bg;

  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
    gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(8, 12);
    STAGE.rng = 0;
    l->unk_10 = 2;
    l->phase++;
  }

  if (l->phase == 1) {
    switch (l->unk_0f) {
      case 0: {
        if (l->unk_10 != 0) {
          l->unk_10--;
          break;
        }
        if (((SHADOW_BGHOFS(n >> 4) & 0x1E0) == 0) && ((RANDOM(STAGE.rng) & 1) == 0) && (EVENT_STEP < 2)) {
          CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_83), NEXT_SCREEN(n >> 4), BG_SCREEN_SIZE);
          l->unk_10 = 2;
          l->unk_0f++;
        } else if ((SHADOW_BGHOFS(n >> 4) & 0xE0) == 0) {
          MemFill32(0, NEXT_SCREEN(n >> 4), BG_SCREEN_SIZE);
        }
        break;
      }
      case 1: {
        if (l->unk_10 != 0) {
          l->unk_10--;
          break;
        }
        if ((SHADOW_BGHOFS(n >> 4) & 0xE0) == 0) {
          CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_84), NEXT_SCREEN(n >> 4), BG_SCREEN_SIZE);
          l->unk_10 = 2;
          l->unk_0f++;
        }
        break;
      }
      case 2: {
        if (l->unk_10 != 0) {
          l->unk_10--;
          break;
        }
        if (((SHADOW_BGHOFS(n >> 4) & 0x1E0) == 0) && (((RANDOM(STAGE.rng) & 3) == 0) || (EVENT_STEP >= 2))) {
          CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_87), NEXT_SCREEN(n >> 4), BG_SCREEN_SIZE);
          l->unk_10 = 2;
          l->unk_0f++;
        } else {
          u16 ofs = SHADOW_BGHOFS(n >> 4);
          if ((ofs & 0xE0) == 0) {
            ofs &= 0x100;
            CpuFastCopy(BGMAP((!ofs ? BG_MISSILE_FACTORY_85 : BG_MISSILE_FACTORY_86)), (u8*)SCREEN_ADDR(n >> 4) + (ofs ? 0 : BG_SCREEN_SIZE), BG_SCREEN_SIZE);
          }
        }
        break;
      }
      case 3: {
        if (l->unk_10 != 0) {
          l->unk_10--;
          break;
        }
        if ((SHADOW_BGHOFS(n >> 4) & 0xE0) == 0) {
          CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_88), NEXT_SCREEN(n >> 4), BG_SCREEN_SIZE);
          l->unk_10 = 2;
          l->unk_0f = 0;
        }
        break;
      }
    }
    SHADOW_BGHOFS(n >> 4) += 19;
    if (EVENT_STEP > 2) {
      gVideoRegBuffer.dispcnt &= ~(n << 8);
      gBlendRegBuffer.bldcnt = 0;
      l->unk_0f = 0;
      l->phase = 2;
    }

  } else if (l->phase == 2) {
    if (l->unk_0f == 0) {
      const StageTileData* set = mapDef->tileData;
      Tile* tiles;
      Chunk* chunks;
      LoadChunk(15, 9, 0);
      LoadChunk(16, 9, 0);
      LoadChunk(15, 10, 0);
      LoadChunk(16, 10, 54);
      tiles = (Tile*)(set->tiles + PTR_U32(&set->tiles));
      chunks = (Chunk*)(set->chunks + PTR_U32(&set->tiles));
      LayerRenderer_Reset(&l->gfx, &l->viewportLeftTopPixel, SCREEN_ADDR(l->bg >> 4), tiles, chunks, mapDef->maps[l->type]);
      (l->prevViewportLeftTopPixel).x = (l->prevViewportLeftTopPixel).y = -0x7FFFFFFF;
      (l->work).missileLayer5.speed.x = 0;
      (l->work).missileLayer5.speed.y = 0;
      (l->work).missileLayer5.pos.x = 0;
      (l->work).missileLayer5.pos.y = 0;
      gVideoRegBuffer.dispcnt |= (n << 8);
      l->unk_0f++;
    }
    if ((l->work).missileLayer5.pos.x < PIXEL(480)) {
      (l->work).missileLayer5.speed.x += 4;
      if ((l->work).missileLayer5.speed.x > 0x400) {
        (l->work).missileLayer5.speed.x = 0x400;
      }
      (l->work).missileLayer5.pos.x += (l->work).missileLayer5.speed.x;
      if ((l->work).missileLayer5.speed.x > 0xFF) {
        (l->work).missileLayer5.speed.y++;
        if ((l->work).missileLayer5.speed.y > 0x400) {
          (l->work).missileLayer5.speed.y = 0x400;
        }
        (l->work).missileLayer5.pos.y -= (l->work).missileLayer5.speed.y;
      }
      (l->scrollOffset).x = (l->work).missileLayer5.pos.x >> 8;
      (l->scrollOffset).y = (l->work).missileLayer5.pos.y >> 8;
    }
    if (EVENT_STEP > 3) {
      gVideoRegBuffer.dispcnt &= ~(n << 8);
      l->unk_0f = 0;
      l->phase = 3;
    }

  } else if (l->phase == 3) {
    s16 i;
    if (l->unk_0f == 0) {
      ShiftTiles(255, 90, &sTileShifts1[0]);
      SHADOW_BGCNT(n >> 4) &= 0xFFFC;
      SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(2);
      l->unk_0f++;
    }
    if ((EVENT_STEP == 4) && (CUR_AREA != 8)) {
      gVideoRegBuffer.dispcnt |= (n << 8);
      (l->work).missileLayer5.speed.x = 0;
      (l->work).missileLayer5.speed.y = 0;
      (l->work).missileLayer5.pos.x = 0;
      (l->work).missileLayer5.pos.y = 0;
    } else if ((l->work).missileLayer5.pos.x < PIXEL(272)) {
      gVideoRegBuffer.dispcnt |= (n << 8);
      (l->work).missileLayer5.speed.x += 4;
      if ((l->work).missileLayer5.speed.x > 0x400) {
        (l->work).missileLayer5.speed.x = 0x400;
      }
      (l->work).missileLayer5.pos.x += (l->work).missileLayer5.speed.x;
      if ((l->work).missileLayer5.speed.x > 0xFF) {
        (l->work).missileLayer5.speed.y++;
        if ((l->work).missileLayer5.speed.y > 0x400) {
          (l->work).missileLayer5.speed.y = 0x400;
        }
        (l->work).missileLayer5.pos.y -= (l->work).missileLayer5.speed.y;
      }
    } else {
      gVideoRegBuffer.dispcnt &= ~(n << 8);
    }
    (l->scrollOffset).x = (l->work).missileLayer5.pos.x >> 8;
    (l->scrollOffset).y = (l->work).missileLayer5.pos.y >> 8;

    if ((l->viewportLeftTopPixel).x < 4800) {
      Coords32 c;
      for (i = 0;; i++) {
        c.x = sArea1Colliders[i].c.x - (l->work).missileLayer5.pos.x;
        c.y = sArea1Colliders[i].c.y - (l->work).missileLayer5.pos.y;
        Collider_Add(0x8000 + i, 0x2001, &c, &sAreaColliderRects[sArea1Colliders[i].rect]);
        if (sArea1Colliders[i].more == FALSE) {
          break;
        }
      }
    } else if ((l->viewportLeftTopPixel).x < 5520) {
      Coords32 c;
      for (i = 0;; i++) {
        c.x = sArea2Colliders[i].c.x - (l->work).missileLayer5.pos.x;
        c.y = sArea2Colliders[i].c.y - (l->work).missileLayer5.pos.y;
        Collider_Add(0x8000 + i, 0x2001, &c, &sAreaColliderRects[sArea2Colliders[i].rect]);
        if (sArea2Colliders[i].more == FALSE) {
          break;
        }
      }
    } else if ((l->viewportLeftTopPixel).x < 6240) {
      Coords32 c;
      for (i = 0;; i++) {
        c.x = sArea3Colliders[i].c.x - (l->work).missileLayer5.pos.x;
        c.y = sArea3Colliders[i].c.y - (l->work).missileLayer5.pos.y;
        Collider_Add(0x8000 + i, 0x2001, &c, &sAreaColliderRects[sArea3Colliders[i].rect]);
        if (sArea3Colliders[i].more == FALSE) {
          break;
        }
      }
    }
  }
  AppendQuake(1, &CAM->pos);
#else
  INCFUNC("asm/func/MissileFactory_Layer5Update.inc");
#endif
}

static void MissileFactory_Layer5Draw(MapLayer* l, const MapDef* mapDef) {
  if ((l->phase > 1) && (l->unk_0f != 0)) {
    MapLayer_DrawGeneral(l, mapDef);
  }
}

static void MissileFactory_Layer5Exit(MapLayer* l, const MapDef* _) { gBlendRegBuffer.bldcnt = 0; }

// 区画に入ると入口の扉を閉めて揺らし, 区画を抜けるのを待つ
static void MissileFactory_Layer6Update(MapLayer* l, const MapDef* _) {
  Coords32 c;

  switch (l->phase) {
    case 0: {
      if (EVENT_STEP < 3) {
        return;
      }
      StartPaletteAnimation(PANIM_208, 0);
      CUR_AREA = 8;
      PlaySound(SE_UNK_121);
      l->unk_10 = 0;
      break;
    }
    case 1: {
      StepPaletteAnimation(PANIM_208);
      if (++l->unk_10 >= 12) {
        l->unk_10 = 6;
      }
      ShiftTiles(240, 101, &sTileShifts2[l->unk_10 / 3]);
      ShiftTiles(235, 101, &sTileShifts3[l->unk_10 / 3]);
      if (CUR_AREA != 0) {
        return;
      }
      RemovePaletteAnimation(PANIM_208);
      StartPaletteAnimation(PANIM_213, 0);
      l->phase = 6;
      return;
    }
    case 6: {
      StepPaletteAnimation(PANIM_213);
      l->phase = 2;
      return;
    }
    case 2: {
      RemovePaletteAnimation(PANIM_213);
      if (CUR_AREA == 0) {
        return;
      }
      StartPaletteAnimation(PANIM_207, 0);
      l->unk_10 = 0;
      break;
    }
    case 3: {
      StepPaletteAnimation(PANIM_207);
      if (l->unk_10 % 9 == 0) {
        PlaySound(SE_UNK_120);
      }
      l->unk_10++;
      ShiftTiles((CUR_AREA * 3 + 16) * 15, 101, &sTileShifts1[((l->unk_10 / 3) % 3) + 1]);
      if (l->unk_10 < 26) {
        return;
      }
      c.x = (l->viewportLeftTopPixel).x << 8;
      c.y = (l->viewportLeftTopPixel).y << 8;
      RemovePaletteAnimation(PANIM_207);
      EVENT_STEP = CUR_AREA + 4;
      AppendQuake(16, &c);
      l->unk_10 = 6;
      break;
    }
    case 4: {
      if (--l->unk_10 != 0) {
        return;
      }
      PlaySound(SE_UNK_121);
      StartPaletteAnimation(PANIM_208, 0);
      l->unk_10 = 0;
      break;
    }
    case 5: {
      StepPaletteAnimation(PANIM_208);
      if (++l->unk_10 >= 12) {
        l->unk_10 = 6;
      }
      ShiftTiles((CUR_AREA * 3 + 16) * 15, 101, &sTileShifts2[l->unk_10 / 3]);
      if (CUR_AREA != 0) {
        return;
      }
      RemovePaletteAnimation(PANIM_208);
      StartPaletteAnimation(PANIM_213, 0);
      EVENT_STEP = 4;
      break;
    }
    default: {
      return;
    }
  }
  l->phase++;
}

static void MissileFactory_Layer6Exit(MapLayer* l, const MapDef* _) {
  RemovePaletteAnimation(PANIM_207);
  RemovePaletteAnimation(PANIM_208);
}

static void MissileFactory_Layer7Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    const u16 n = l->bg;
    SHADOW_BGCNT(n >> 4) = (l->prio | l->screenBase) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256;
    SET_SHADOW_BGOFS(n >> 4, 0, 0);
    CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_81), SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE);
    CpuFastCopy(BGMAP(BG_MISSILE_FACTORY_82), SCREEN_ADDR(n >> 4) + BG_SCREEN_SIZE, BG_SCREEN_SIZE);
    l->unk_10 = 0;
    l->phase++;
  }
  l->unk_10 += 4;
}

// BG3 を走査線の帯ごとに違う速さで横へ流す (ラスタースクロール)
static void MissileFactory_Layer7Draw(MapLayer* l, const MapDef* _) {
  u16 x = l->unk_10;
  u32* buf = Malloc(DISPLAY_HEIGHT * sizeof(u32));
  if (buf != NULL) {
    s32 i;
    Intr_RequestRaster32(buf, REG_ADDR_BG3HOFS, 4);
    for (i = 0; i < 80; i++) {
      buf[i] = x >> 6;
    }
    for (; i < 88; i++) {
      buf[i] = x >> 5;
    }
    for (; i < 112; i++) {
      buf[i] = x >> 3;
    }
    for (; i < DISPLAY_HEIGHT; i++) {
      buf[i] = x >> 2;
    }
  }
}

// オメガを描く BG を用意する
static void MissileFactory_Layer8Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) = l->screenBase | (BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_TXT512x256);
    MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
    Bg_LoadMap(n, gBgMapOffsets, BG_MISSILE_FACTORY_89, 0, 0);
    l->phase++;
  }
}

// オメガを BG に描き, オメガの位置に合わせて BG をずらす
static void MissileFactory_Layer8Draw(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (OMEGA_SHOWN) {
    gVideoRegBuffer.dispcnt |= (n << 8);
  } else {
    gVideoRegBuffer.dispcnt &= ~(n << 8);
  }

  if (gWorld.map.reload_graphic) {
    MemFill32(0, SCREEN_ADDR(n >> 4), BG_SCREEN_SIZE * 2);
    Bg_LoadMap(n, gBgMapOffsets, BG_MISSILE_FACTORY_89, 0, 0);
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

static void MissileFactory_Layer9Update(MapLayer* l, const MapDef* _) {
  const u16 n = l->bg;
  if (l->phase == 0) {
    SHADOW_BGCNT(n >> 4) &= 0xFFFC;
    SHADOW_BGCNT(n >> 4) |= BGCNT_PRIORITY(3);
    l->phase++;
  }
}

static void MissileFactory_Layer10Update(MapLayer* l, const MapDef* _) {
  if (l->phase == 0) {
    (l->scrollRate).x = 0xC0;
    (l->scrollOffset).x = 1740;
    l->phase++;
  }
}

void MissileFactory_SetOmega(Solid* p) { STAGE.omega = p; }
