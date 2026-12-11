#include "bg.h"
#include "constants/bg.h"
#include "enemy.h"
#include "entity.h"
#include "game.h"
#include "game/minigame.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "graphics/object.h"
#include "input.h"
#include "palette.h"
#include "palette_animation.h"
#include "solid/amida_bar.h"
#include "sound.h"
#include "vfx.h"
#include "vfx/telop.h"
#include "window.h"

// シエルのミニゲーム "じゅえるイロイロ"
// あみだくじ
// 横方向への経路を出したり消したりして、玉を玉と同じ色のゴールまで導く, 玉の色は5種類
// プレイヤーの残機は3 (3回ミスしたら終了)

// 横棒を選ぶカーソルの移り先, [今の位置][左, 右, 上, 下]
static const u8 sCursorMoves[10][4] = {
    {0, 2, 0, 4},
    {2, 3, 1, 5},
    {0, 1, 0, 6},
    {1, 3, 1, 7},
    {4, 2, 0, 8},
    {2, 3, 1, 9},
    {4, 5, 2, 8},
    {5, 7, 3, 9},
    {8, 6, 4, 8},
    {6, 7, 5, 9},
};

extern const Graphic gGraphic_MinigameCiel;
extern const Palette gPalette_MinigameCiel;

Projectile* CreateCielMinigameProj(void* g, u8 kind1, u8 kind2);
Entity* CreateCielMinigameNextJewel(Entity* g, u8 n, u8 b);
Entity* CreateCielScore(s32 x, s32 y, u32* value, u16 tileNum, u8 palID, u8 digits, u8 showZeros);

#define STATE (&(g->scene).mg.ciel)

void CielMinigame_Init(GameState* g) {
  Coords32* center = &g->unk_0dc4;
  u8 i;

  center->x = PIXEL(120), center->y = PIXEL(80);

  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= (DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
  SHADOW_BGCNT(1) = BGCNT_SCREENBASE(2) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2);
  SHADOW_BGCNT(2) = BGCNT_SCREENBASE(4) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3);
  SET_SHADOW_BGOFS(1, 0, 0);
  SET_SHADOW_BGOFS(2, 0, 0);

  LoadGraphic(&gGraphic_MinigameCiel, CHAR_BASE(1));
  LoadPalette(&gPalette_MinigameCiel, 0);
  Bg_LoadMapTo(g->menuBgMap1, gBgMapOffsets, BG_MINIGAME_CIEL, 0, 0);
  Bg_LoadMap(USE_BG2, gBgMapOffsets, BG_MINIGAME_CIEL_BG, 0, 0);
  LOAD_OBJECT_GRAPHIC(OM233_UNK);
  LOAD_OBJECT_GRAPHIC(OM234_UNK);
  LOAD_OBJECT_GRAPHIC(OM000_COMMON_FX);

  STATE->phase = 0, STATE->unk_05 = 0;
  STATE->score = 0;
  STATE->displayScore = gSystemSaveData.minigameHiscores[MINIGAME_CIEL];
  STATE->bgScroll = 0;
  for (i = 0; i < 5; i++) {
    STATE->dropJewels[i] = 0xFF;
  }
  STATE->spawnTimer = 0;
  STATE->spawnInterval = 120;
  for (i = 0; i < 4; i++) {
    STATE->nextJewels[i] = RANDOM2(gGameState.save.rng) % 5;
  }
  for (i = 0; i < 5; i++) {
    STATE->boxJewels[i] = 0;
  }
  for (i = 0; i < 10; i++) {
    STATE->bars[i] = 0xFF;
    STATE->barJewels[i] = 0;
  }
  STATE->bars[0] = 0;
  STATE->bars[2] = 1;
  STATE->bars[5] = 2;
  STATE->bars[7] = 3;
  STATE->bars[8] = 4;
  STATE->cursor = 0;
  STATE->unk_23 = 0;

  for (i = 0; i < 5; i++) {
    CreateCielMinigameProj(g, 0, i);
    CreateCielMinigameProj(g, 1, i);
  }
  for (i = 0; i < 4; i++) {
    CreateCielMinigameNextJewel((Entity*)g, i, 0);
  }
  for (i = 0; i < 10; i++) {
    CreateAmidaBar(g, AMIDA_BAR_COVER, i);
  }
  CreateAmidaBar(g, AMIDA_BAR_CURSOR, 0);
  STATE->scoreDisplay = CreateCielScore(PIXEL(216), PIXEL(88), &STATE->displayScore, 0, 0, 5, TRUE);

  STATE->startFreeEnemySlots = STATE->minFreeEnemySlots = gEnemyHeaderPtr->remaining;
  STATE->fallSpeed = 0x40;
  STATE->jewelSpawned = TRUE;
  STATE->misses = 0;
  STATE->shownMisses = 0;
  STATE->timer = 0;
  STATE->newHiscore = FALSE;
  STATE->blinkTimer = 0;

  StartPaletteAnimation(PANIM_214, 0);
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN0_ON;
  gWindowRegBuffer.winin[0] = WININ_WIN0_BG1 | WININ_WIN0_OBJ;
  gWindowRegBuffer.winin[2] |= WINOUT_WIN01_BG2;
  gWindowRegBuffer.winH.half[0] = WIN_RANGE(208, 224);
  gWindowRegBuffer.winV.half[0] = WIN_RANGE(8, 56);
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
}

// 残差はカーソルを動かした後の比較の前の lsls/lsrs 2 命令のみ, 他は全部一致
// 表 sCursorMoves を const なしの型で読むと一致する (static u8 + section(".rodata") で ROM OK を確認済み), 原典は別の TU で const 定義, ここから const なしの extern で見ていた可能性
// 表は各ファイルの .data の並びではなく .rodata の並び (0x08386B58, zero.o と copy_x.o の .rodata の間) にあるので, この .c で const なしで定義していたとは考えにくい
// 表を const のまま引くと読み直しが合わない (const-table-reread, docs/memo/const-table-reread.md)
NON_MATCH bool32 CielMinigame_Update(GameState* g) {
#ifdef NONMATCHING_C
  u8 i;

  STATE->bgScroll += 0x80;
  SHADOW_BGHOFS(2) = STATE->bgScroll >> 8;
  SHADOW_BGVOFS(2) = -(STATE->bgScroll >> 8);
  StepPaletteAnimation(PANIM_214);

  if (STATE->phase < 3) {
    STATE->blinkTimer++;
    if ((STATE->blinkTimer & 0x1F) < 16) {
      STATE->scoreDisplay->work[3] = TRUE;
    } else {
      STATE->scoreDisplay->work[3] = FALSE;
    }
  } else {
    STATE->scoreDisplay->work[3] = TRUE;
    if (STATE->score > STATE->displayScore) {
      STATE->displayScore++;
      if (!STATE->newHiscore && gSystemSaveData.minigameHiscores[MINIGAME_CIEL] < STATE->displayScore) {
        PlaySound(SE_MINIGAME_HISCORE);
        STATE->newHiscore++;
      }
      if (!(STATE->displayScore & 3) && !isSoundPlaying(SE_MINIGAME_HISCORE)) {
        PlaySound(SE_MINIGAME_SCORE);
      }
    }
  }

  switch (STATE->phase) {
    case 0: {
      PlayBGM(BGM_EXTRA);
      STATE->timer = 0;
      STATE->phase++;
      return TRUE;
    }
    case 1: {
      if (STATE->timer++ > 32) {
        CreateTelop(TELOP_MISSION_START);
        STATE->timer = 0;
        STATE->phase++;
      }
      return TRUE;
    }
    case 2: {
      if (STATE->timer++ > 120) {
        STATE->displayScore = 0;
        STATE->phase++;
      }
      return TRUE;
    }
    case 3: {
      if (STATE->misses > 2) {
        CreateTelop(TELOP_GAME_OVER);
        FadeOutBGM(BGM_EXTRA);
        STATE->timer = 0;
        STATE->phase++;
      }
      break;
    }
    case 4: {
      if (STATE->timer++ > 160) {
        gGameState.frames = 64;
        STATE->phase++;
      }
      break;
    }
    case 5: {
      if (gGameState.frames == 32) {
        return FALSE;
      }
      break;
    }
  }

  STATE->spawnTimer++;
  if (STATE->spawnTimer > STATE->spawnInterval) {
    STATE->spawnTimer = STATE->spawnInterval;
  }
  if (gEnemyHeaderPtr->remaining != 0 && STATE->minFreeEnemySlots <= gEnemyHeaderPtr->remaining && STATE->jewelSpawned && STATE->spawnTimer == STATE->spawnInterval) {
    u8 start = RANDOM2(gGameState.save.rng) % 5;
    for (i = 0; i < 5; i++) {
      s32 col = (i + start) % 5;
      if (STATE->dropJewels[col] == 0xFF) {
        STATE->dropJewels[col] = STATE->nextJewels[0];
        STATE->nextJewels[0] = STATE->nextJewels[1];
        STATE->nextJewels[1] = STATE->nextJewels[2];
        STATE->nextJewels[2] = STATE->nextJewels[3];
        STATE->nextJewels[3] = RANDOM2(gGameState.save.rng) % 5;
        STATE->spawnTimer = 0;
        switch (STATE->startFreeEnemySlots - STATE->minFreeEnemySlots) {
          case 0: {
            if (STATE->fallSpeed < 0x180) {
              STATE->fallSpeed += 20;
            } else if (STATE->phase <= 3) {
              PlaySound(SE_NOTIFICATION);
              STATE->fallSpeed = 0x40;
              STATE->minFreeEnemySlots--;
            }
            break;
          }
          case 1: {
            if (STATE->fallSpeed < 0x400) {
              STATE->fallSpeed += 20;
            }
            break;
          }
        }
        STATE->jewelSpawned = FALSE;
        break;
      }
    }
  }

  if (STATE->phase <= 3) {
    if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
      if (STATE->barJewels[STATE->cursor] == 0) {
        if (STATE->bars[STATE->cursor] == 0xFF) {
          STATE->bars[STATE->cursor] = 0;
        } else {
          STATE->bars[STATE->cursor] = 0xFF;
        }
        PlaySound(SE_TOGGLE);
      }
    } else {
      u8 dir = 0xFF;
      if (gInput[0].repeat & DPAD_LEFT) {
        dir = 0;
      } else if (gInput[0].repeat & DPAD_RIGHT) {
        dir = 1;
      } else if (gInput[0].repeat & DPAD_UP) {
        dir = 2;
      } else if (gInput[0].repeat & DPAD_DOWN) {
        dir = 3;
      }
      if (dir != 0xFF) {
        u8 prev = STATE->cursor;
        STATE->cursor = sCursorMoves[prev][dir];
        if (prev != STATE->cursor) {
          PlaySound(SE_CURSOR);
        }
      }
    }
  }

  if (STATE->misses != STATE->shownMisses) {
    BgMapEntry* map;
    STATE->shownMisses = STATE->misses;
    PlaySound(SE_NOT_ALLOWED);
    map = g->menuBgMap1;
    switch (STATE->misses) {
      case 1: {
        map[8 * 32 + 23] = 0x3092;
        map[8 * 32 + 24] = 0x3093;
        map[9 * 32 + 23] = 0x3098;
        map[9 * 32 + 24] = 0x3099;
        break;
      }
      case 2: {
        map[8 * 32 + 23] = 0x3092;
        map[8 * 32 + 24] = 0x3093;
        map[9 * 32 + 23] = 0x3098;
        map[9 * 32 + 24] = 0x3099;
        map[8 * 32 + 25] = 0x3094;
        map[8 * 32 + 26] = 0x3095;
        map[9 * 32 + 25] = 0x3098;
        map[9 * 32 + 26] = 0x3099;
        break;
      }
      case 3: {
        map[8 * 32 + 23] = 0x3092;
        map[8 * 32 + 24] = 0x3093;
        map[9 * 32 + 23] = 0x3098;
        map[9 * 32 + 24] = 0x3099;
        map[8 * 32 + 25] = 0x3094;
        map[8 * 32 + 26] = 0x3095;
        map[9 * 32 + 25] = 0x3098;
        map[9 * 32 + 26] = 0x3099;
        map[8 * 32 + 27] = 0x3096;
        map[8 * 32 + 28] = 0x3097;
        map[9 * 32 + 27] = 0x3098;
        map[9 * 32 + 28] = 0x3099;
        break;
      }
    }
    RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  }
  return TRUE;
#else
  INCFUNC("asm/func/CielMinigame_Update.inc");
#endif
}

bool32 CielMinigame_Exit(GameState* g) {
  if (gSystemSaveData.minigameHiscores[MINIGAME_CIEL] < STATE->score) {
    gSystemSaveData.minigameHiscores[MINIGAME_CIEL] = STATE->score;
    SystemData_Save();
  }

  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
  RemovePaletteAnimation(PANIM_214);
  return FALSE;
}

#undef STATE
