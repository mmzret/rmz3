#include <string.h>

#include "entity.h"
#include "game.h"
#include "game/minigame.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "player.h"
#include "player/minigame.h"
#include "sound.h"
#include "text.h"
#include "vfx.h"
#include "vfx/telop.h"
#include "world.h"

// ゼロのミニゲーム "メルネットたたき"
// 蜂 (メルネット) をリコイルロッド(src/weapon/minigame_rod.c) で突いて倒す
// 赤くて硬いメルネットはチャージ攻撃でしか倒せず, 倒した数が10の倍数になると出る
// プレイヤーの残機は3

// 文字列はファイルの終わりで定義する, 先に定義すると 4 バイト境界に置くと分かってしまい (varasm.c の CONSTANT_ALIGNMENT), memcpy がインライン展開される
VFX* CreateMinigameVFXFace(void* state, Coords32* c, u8 face, u8* life, u8 index);
Entity* CreateZeroMinigameMellnet(ZeroMinigameState* s, Coords32* c, u8 n, bool8 big);

static char sZeroMinigameScoreLabel[6];
static char sZeroMinigameHiScoreLabel[9];

static bool32 ZeroMinigame_Phase0(GameState*);
static bool32 ZeroMinigame_Phase1(GameState*);
static bool32 ZeroMinigame_Phase2(GameState*);

const MinigameFunc gZeroMinigamePhases[3] = {
    ZeroMinigame_Phase0,
    ZeroMinigame_Phase1,
    ZeroMinigame_Phase2,
};

// メルネットを出す位置, 画面の左右の端から見た相対座標, 添字は 左上, 右上, 左中, 右中, 左下, 右下
static const Coords32 sMellnetSpawnOffsets[6] = {
    {-0x2000, 0x1000},
    {+0x2000, 0x1000},
    {-0x2000, 0x4800},
    {+0x2000, 0x4800},
    {-0x2000, 0x8000},
    {+0x2000, 0x8000},
};

// メルネットが飛んでいく先, sMellnetSpawnOffsets と同じ添字
static const Coords32 sMellnetTargetOffsets[6] = {
    {+0x2800, 0x1000},
    {-0x2800, 0x1000},
    {+0x1800, 0x4800},
    {-0x1800, 0x4800},
    {+0x2800, 0x8000},
    {-0x2800, 0x8000},
};

// 海上のハイウェイ跡地のマップと使う絵を読み込み, ゼロと右下の残機の顔を出して状態を初期化する
void ZeroMinigame_Init(GameState* g) {
  ZeroMinigameState* s = &(g->scene).mg.zero;
  Coords32* center = &g->unk_0dc4;
  Coords32 c;
  s32 i;

  center->x = PIXEL(11880), center->y = PIXEL(240);
  World_Reset(ST_OCEAN, center);

  LOAD_OBJECT_GRAPHIC(OM071_MELLNET);
  LOAD_OBJECT_GRAPHIC_EX(OM158_ZERO_FACE_ICON, 900, 8);
  LOAD_OBJECT_GRAPHIC_EX(OM000_COMMON_FX, 240, 14);

  c.x = PIXEL(11880), c.y = PIXEL(180);
  s->player = CreateZeroMini(s, &c, 0);
  pZero2 = (Player*)s->player;

  for (i = 0; i < 3; i++) {
    c.x = PIXEL(11992) - PIXEL(16) * (i + 1), c.y = PIXEL(296);
    CreateMinigameVFXFace(s, &c, 0, &s->life, i);
  }

  s->life = 3;
  s->timer = 0;
  g->unk_006 = 96;
  g->unk_008[0] = RANDOM2(gGameState.save.rng) % 6;
  g->unk_008[1] = 0;
  s->phase = 0;
  s->step = 0;
  s->unk_08 = 0;
  s->unk_0a = 0;
  s->elapsed = 0;
  s->unk_1c = 0;
  s->scrollX = 0;
  s->unk_2c = 0;
  s->score = 0;
  s->unk_34 = 448;
  s->scrollWrapped = FALSE;
  s->spawned = 0;
  s->unk_20 = 0;
  s->unk_24 = 0;
  s->unk_28 = 0;
  s->unk_2a = 0;
  g->frames = 0;
  s->hiscore = gSystemSaveData.minigameHiscores[MINIGAME_ZERO];
  s->newHiscore = FALSE;
  PlayBGM(BGM_REBORN_FACTORY);
}

bool32 ZeroMinigame_Update(GameState* g) {
  ZeroMinigameState* s = &(g->scene).mg.zero;
  return (gZeroMinigamePhases[s->phase])(g);
}

// 少し待って MISSION START のテロップを出し, それが消えたら次の phase へ進む, その間もスコアとハイスコアを描く
static bool32 ZeroMinigame_Phase0(GameState* g) {
  ZeroMinigameState* s = &(g->scene).mg.zero;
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
  memcpy(score, sZeroMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 1, 0);
  total = s->score;
  TextPrinter_PrintMinigameScore(total, 10, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
  }
  memcpy(hiscore, sZeroMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 0);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  return TRUE;
}

// 間隔を空けて 6 方向のどこかからメルネットを出し (10 体ごとに 1 体は硬いメルネット), スコアを描いて, 残機が尽きたら次の phase へ進む
// 271 対 270 命令, 残差は先頭の横スクロールのレジスタの入れ替わり (HarpuiaMinigame_Phase1 と同じ), 普通のメルネットの x の if/else の腕で原典は定数を別々のレジスタに置き, 足し算が合流しないこと
// 試済: 硬いメルネットは c.x と c.y を両方の腕に書く (採用), 中心をローカルに受ける, x を三項演算子で, 未: Tier C の宣言順
NON_MATCH static bool32 ZeroMinigame_Phase1(GameState* g) {
#ifdef NONMATCHING_C
  ZeroMinigameState* s = &(g->scene).mg.zero;
  char score[6];
  char hiscore[9];
  u32 total;
  bool8 wrapped;

  s->elapsed++;
  if (s->scrollX >= PIXEL(960)) {
    g->unk_0dc4.x -= PIXEL(960);
    s->scrollX -= PIXEL(960);
    s->player->pos.x -= PIXEL(960);
    wrapped = TRUE;
  } else {
    wrapped = FALSE;
  }
  s->scrollWrapped = wrapped;
  s->timer++;

  if (s->player->mode[0] <= ENTITY_UPDATE && s->timer % g->unk_006 == 0) {
    Coords32 c;
    Entity* e;
    if ((s->spawned + 1) % 10 == 0) {
      g->unk_008[0] = (RANDOM2(gGameState.save.rng) & 1) + 2;
      if (g->unk_008[0] & 1) {
        c.x = sMellnetSpawnOffsets[g->unk_008[0]].x + PIXEL(12000);
        c.y = sMellnetSpawnOffsets[g->unk_008[0]].y + PIXEL(160);
      } else {
        c.x = sMellnetSpawnOffsets[g->unk_008[0]].x + PIXEL(11760);
        c.y = sMellnetSpawnOffsets[g->unk_008[0]].y + PIXEL(160);
      }
      e = CreateZeroMinigameMellnet(s, &c, 0, TRUE);
    } else {
      if (s->spawned % 10 != 0) {
        g->unk_008[0] = RANDOM2(gGameState.save.rng) % 6;
      }
      if (g->unk_008[0] & 1) {
        c.x = sMellnetSpawnOffsets[g->unk_008[0]].x + PIXEL(12000);
      } else {
        c.x = sMellnetSpawnOffsets[g->unk_008[0]].x + PIXEL(11760);
      }
      c.y = sMellnetSpawnOffsets[g->unk_008[0]].y + PIXEL(160);
      e = CreateZeroMinigameMellnet(s, &c, 0, FALSE);
    }
    if (e != NULL) {
      if (g->unk_008[0] & 1) {
        UNK_COORD(e)->x = sMellnetTargetOffsets[g->unk_008[0]].x + PIXEL(12000);
      } else {
        UNK_COORD(e)->x = sMellnetTargetOffsets[g->unk_008[0]].x + PIXEL(11760);
      }
      UNK_COORD(e)->y = sMellnetTargetOffsets[g->unk_008[0]].y + PIXEL(160);
      s->spawned++;
      if (s->spawned <= 19) {
        g->unk_006 = 88;
      } else if (s->spawned <= 39) {
        g->unk_006 = 76;
      } else {
        g->unk_006 = 64;
      }
    }
  }

  memcpy(score, sZeroMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 1, 0);
  total = s->score;
  TextPrinter_PrintMinigameScore(total, 10, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
    if (!s->newHiscore) {
      s->newHiscore = TRUE;
      PlaySound(SE_MINIGAME_HISCORE);
    }
  }
  memcpy(hiscore, sZeroMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 0);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  if (s->life == 0) {
    s->phase++;
    s->step = 0;
  }
  return TRUE;
#else
  INCFUNC("asm/func/ZeroMinigame_Phase1.inc");
#endif
}

// GAME OVER を出して BGM を止め, 表示が消えてから少し待ってミニゲームを終える
static bool32 ZeroMinigame_Phase2(GameState* g) {
  ZeroMinigameState* s = &(g->scene).mg.zero;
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
      FadeOutBGM(BGM_REBORN_FACTORY);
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
  memcpy(score, sZeroMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 1, 0);
  total = s->score;
  TextPrinter_PrintMinigameScore(total, 10, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
  }
  memcpy(hiscore, sZeroMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 0);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  return TRUE;
}

bool32 ZeroMinigame_Exit(GameState* g) {
  ZeroMinigameState* s = &(g->scene).mg.zero;
  if (s->step == 0) {
    s->timer = 2;
    s->step++;
    return TRUE;
  }
  if (s->step == 1) {
    if ((s->timer <= 0 || (--(s->timer) <= 0))) {
      if (s->hiscore > gSystemSaveData.minigameHiscores[MINIGAME_ZERO]) {
        gSystemSaveData.minigameHiscores[MINIGAME_ZERO] = s->hiscore;
        SystemData_Save();
      }
      return FALSE;
    }
  }
  return TRUE;
}

static char sZeroMinigameScoreLabel[] = "SCORE";
static char sZeroMinigameHiScoreLabel[] = "HI-SCORE";
