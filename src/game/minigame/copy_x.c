#include <string.h>

#include "entity.h"
#include "game.h"
#include "game/minigame.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "player/minigame.h"
#include "sound.h"
#include "text.h"
#include "vfx.h"
#include "vfx/telop.h"
#include "world.h"

// コピーエックスのミニゲーム "ヒとミズとデンキと"
// LRボタンで属性切り替え、 Bボタンで攻撃
// コンベアに乗った属性パネルを弱点属性で攻撃することで破壊していく
// コンベアに乗った属性パネルが落下する前に破壊できないとミス
// プレイヤーの残機は3 (3回ミスしたら終了)

// 文字列はファイルの終わりで定義する, 先に定義すると 4 バイト境界に置くと分かってしまい (varasm.c の CONSTANT_ALIGNMENT), memcpy がインライン展開される
struct MinigameProjectile* CreateMinigameCopyXTarget(void* q, Coords32* c, u8 kind);
VFX* CreateMinigameVFXCopyXSlot(Coords32* c, u8 n);
VFX* CreateMinigameVFXFace(void* state, Coords32* c, u8 face, u8* life, u8 index);

static char sCopyXMinigameScoreLabel[6];
static char sCopyXMinigameHiScoreLabel[9];

// 兵器再生工場のマップと使う絵を読み込み, 属性の表示とコピーエックスと右下の残機の顔を出して状態を初期化する
void CopyXMinigame_Init(GameState* g) {
  CopyXMinigameState* s = &(g->scene).mg.copyX;
  Coords32* center = &g->unk_0dc4;
  Coords32 c;
  s32 i;

  center->x = PIXEL(360), center->y = PIXEL(240);
  World_Reset(ST_REPAIR_FACTORY, center);

  LOAD_OBJECT_GRAPHIC(OM014_CHIPICON);
  LOAD_OBJECT_GRAPHIC(OM091_COPYX_FIRE_SHOT);
  LOAD_OBJECT_GRAPHIC(OM092_COPYX_ELEC_ICE_SHOT);
  LOAD_OBJECT_GRAPHIC(OM095_COPYX_CHARGE);
  LOAD_OBJECT_GRAPHIC_EX(OM014_CHIPICON, 0, 7);
  LOAD_OBJECT_GRAPHIC(OM244_COPYX_MINIGAME_SLOT);
  CreateMinigameVFXCopyXSlot(&c, 0);
  LOAD_OBJECT_GRAPHIC_EX(OM000_COMMON_FX, 370, 14);
  LOAD_OBJECT_GRAPHIC_EX(OM159_COPY_X_ICON, 480, 9);

  c.x = PIXEL(280), c.y = PIXEL(246);
  CreatePlayerCopyX((MinigameState*)s, &c, 0);
  for (i = 0; i < 3; i++) {
    c.x = PIXEL(472) - PIXEL(16) * (i + 1), c.y = PIXEL(296);
    CreateMinigameVFXFace(s, &c, 2, &s->life, i);
  }

  s->life = 3;
  s->timer = 0;
  s->spawnInterval = 120;
  s->waves = 0;
  s->phase = 0;
  s->step = 0;
  s->elapsed = 0;
  s->defeated = 0;
  s->hiscore = gSystemSaveData.minigameHiscores[MINIGAME_COPY_X];
  s->newHiscore = FALSE;
  PlayBGM(BGM_NEOARCADIA3);
  g->frames = 0;
}

static bool32 CopyXMinigame_Phase0(GameState* g);
static bool32 CopyXMinigame_Phase1(GameState* g);
static bool32 CopyXMinigame_Phase2(GameState* g);

bool32 CopyXMinigame_Update(GameState* g) {
  static const MinigameFunc sCopyXMinigamePhases[3] = {
      CopyXMinigame_Phase0,
      CopyXMinigame_Phase1,
      CopyXMinigame_Phase2,
  };  // 0x08386B80

  CopyXMinigameState* s = &(g->scene).mg.copyX;
  return (sCopyXMinigamePhases[s->phase])(g);
}

// 少し待って MISSION START のテロップを出し, それが消えたら次の phase へ進む, その間もスコア (壊したパネルの数) とハイスコアを描く
static bool32 CopyXMinigame_Phase0(GameState* g) {
  CopyXMinigameState* s = &(g->scene).mg.copyX;
  char score[6];
  char hiscore[9];
  u32 total;
  switch (s->step) {
    case 0: {
      s->timer = 60;
      s->step++;
      FALLTHROUGH;
    }
    case 1: {
      if (--s->timer == 0) {
        s->step++;
      }
      break;
    }
    case 2: {
      s->alert = CreateTelop(TELOP_MISSION_START);
      PlaySound(SE_CUTSCENE);
      s->step++;
      FALLTHROUGH;
    }
    case 3: {
      if (s->alert->mode[0] > ENTITY_UPDATE) {
        s->phase++;
        s->step = 0;
      }
      break;
    }
  }
  memcpy(score, sCopyXMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 18, 0);
  total = s->defeated;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
  }
  memcpy(hiscore, sCopyXMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 1);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 1);
  return TRUE;
}

// 間隔を空けて乱数の属性のパネルを流し (流した数が増えるほど間隔が短い), スコアを描いて, 残機が尽きたら次の phase へ進む
static bool32 CopyXMinigame_Phase1(GameState* g) {
  CopyXMinigameState* s = &(g->scene).mg.copyX;
  char score[6];
  char hiscore[9];
  u32 total;

  s->elapsed++;
  s->timer++;
  if (s->timer % s->spawnInterval == 0) {
    Coords32 c;
    u8 element;
    RANDOM2(gGameState.save.rng);
    element = RANDOM2(gGameState.save.rng) % 3;
    c.x = PIXEL(360), c.y = PIXEL(240);
    c.x += PIXEL(80);
    c.y -= PIXEL(48);
    CreateMinigameCopyXTarget(s, &c, element);
    s->waves++;
    s->timer = 0;
    if (s->waves <= 3) {
      s->spawnInterval = 120;
    } else if (s->waves <= 11) {
      s->spawnInterval = 112;
    } else if (s->waves <= 23) {
      s->spawnInterval = 104;
    } else if (s->waves <= 31) {
      s->spawnInterval = 96;
    } else if (s->waves <= 47) {
      s->spawnInterval = 88;
    } else {
      s->spawnInterval = 70;
    }
  }

  memcpy(score, sCopyXMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 18, 0);
  total = s->defeated;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
    if (!s->newHiscore) {
      s->newHiscore = TRUE;
      PlaySound(SE_MINIGAME_HISCORE);
    }
  }
  memcpy(hiscore, sCopyXMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 1);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 1);
  if (s->life == 0) {
    s->phase++;
    s->step = 0;
  }
  return TRUE;
}

// GAME OVER を出して BGM を止め, 表示が消えてから少し待ってミニゲームを終える
static bool32 CopyXMinigame_Phase2(GameState* g) {
  CopyXMinigameState* s = &(g->scene).mg.copyX;
  char score[6];
  char hiscore[9];
  u32 total;
  switch (s->step) {
    case 0: {
      s->timer = 60;
      s->step++;
      FALLTHROUGH;
    }
    case 1: {
      if (--s->timer == 0) {
        s->step++;
      }
      break;
    }
    case 2: {
      s->alert = CreateTelop(TELOP_GAME_OVER);
      FadeOutBGM(BGM_NEOARCADIA3);
      s->step++;
      FALLTHROUGH;
    }
    case 3: {
      if (s->alert->mode[0] > ENTITY_UPDATE) {
        s->step++;
      }
      break;
    }
    case 4: {
      gGameState.frames = 64;
      s->step++;
      FALLTHROUGH;
    }
    case 5: {
      if (gGameState.frames == 32) {
        s->timer = 0;
        s->step = 0;
        return FALSE;
      }
      break;
    }
  }
  memcpy(score, sCopyXMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 18, 0);
  total = s->defeated;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
  }
  memcpy(hiscore, sCopyXMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 1);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 1);
  return TRUE;
}

bool32 CopyXMinigame_Exit(GameState* g) {
  CopyXMinigameState* s = &(g->scene).mg.copyX;
  if (s->step == 0) {
    s->timer = 2;
    s->step++;
    return TRUE;
  }
  if (s->step == 1) {
    if ((s->timer <= 0 || (--(s->timer) <= 0))) {
      if (s->hiscore > gSystemSaveData.minigameHiscores[MINIGAME_COPY_X]) {
        gSystemSaveData.minigameHiscores[MINIGAME_COPY_X] = s->hiscore;
        SystemData_Save();
      }
      return FALSE;
    }
  }
  return TRUE;
}

static char sCopyXMinigameScoreLabel[] = "SCORE";
static char sCopyXMinigameHiScoreLabel[] = "HI-SCORE";
