#include <string.h>

#include "enemy.h"
#include "entity.h"
#include "entity_macros.h"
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

// ハルピュイアのミニゲーム "とりでキルキル"
// 強制スクロールのステージを進みながら敵を撃破したり、アイテムを取りながらスコアを稼ぐ, Aボタンでジャンプ, Bボタンで攻撃
// 敵に接触すると1ミス, プレイヤーの残機は3 (3回ミスしたら終了, ただし落下死は即ゲームオーバー)

// 文字列はファイルの終わりで定義する, 先に定義すると 4 バイト境界に置くと分かってしまい (varasm.c の CONSTANT_ALIGNMENT), memcpy がインライン展開される
VFX* CreateMinigameVFXFace(void* state, Coords32* c, u8 face, u8* life, u8 index);
void* CreateHarpuiaMinigameMellnet(HarpuiaMinigameState* s, Coords32* c, u8 n, bool8 big);
void* CreateMinigameSpikedPillar(void* q, Coords32* c, u8 kind);
void* CreateMinigameECrystal(void* q, Coords32* c, u8 kind);

static char sHarpuiaMinigameScoreLabel[6];
static char sHarpuiaMinigameHiScoreLabel[9];

static bool32 HarpuiaMinigame_Phase0(GameState* g);
static bool32 HarpuiaMinigame_Phase1(GameState* g);
static bool32 HarpuiaMinigame_Phase2(GameState* g);

const MinigameFunc gHarpuiaMinigamePhases[3] = {
    HarpuiaMinigame_Phase0,
    HarpuiaMinigame_Phase1,
    HarpuiaMinigame_Phase2,
};

// エリア X-2 のマップと使う絵を読み込み, ハルピュイアと右下の残機の顔を出して状態を初期化する
void HarpuiaMinigame_Init(GameState* g) {
  HarpuiaMinigameState* s = &(g->scene).mg.harpuia;
  Coords32* center = &g->unk_0dc4;
  Coords32 c;
  s32 i;

  center->x = PIXEL(360), center->y = PIXEL(240);
  World_Reset(ST_AREA_X2, center);

  LOAD_OBJECT_GRAPHIC_EX(OM071_MELLNET, 0, 7);
  LOAD_OBJECT_GRAPHIC_EX(OM243_SPIKED_PILLAR, 200, 8);
  LOAD_OBJECT_GRAPHIC_EX(OM161_HARPUIA_ICON, 480, 9);
  LOAD_OBJECT_GRAPHIC(OM170_ECRYSTAL);
  LOAD_OBJECT_GRAPHIC_EX(OM000_COMMON_FX, 240, 14);

  c.x = PIXEL(300), c.y = PIXEL(240);
  s->player = CreatePlayerHarpuia(s, &c, 0);
  pZero2 = (Player*)s->player;

  for (i = 0; i < 3; i++) {
    c.x = PIXEL(472) - PIXEL(16) * (i + 1), c.y = PIXEL(296);
    CreateMinigameVFXFace(s, &c, 3, &s->life, i)->link = (void*)g;
  }

  s->life = 3;
  s->timer = 0;
  g->unk_006 = 120;
  g->unk_008[0] = 0, g->unk_008[1] = 0;
  s->phase = 0;
  s->step = 0;
  s->elapsed = 0;
  s->defeated = 0;
  s->scrollX = 0;
  s->unk_2c = 0;
  s->crystals = 0;
  s->hits = 0;
  s->scrollSpeed = PIXEL(2);
  s->scrollWrapped = FALSE;
  s->mellnets[0] = NULL;
  s->mellnets[1] = NULL;
  s->mellnetTimers[0] = 0;
  s->mellnetTimers[1] = 0;
  s->hiscore = gSystemSaveData.minigameHiscores[MINIGAME_HARPUIA];
  s->newHiscore = FALSE;
  PlayBGM(BGM_HIGHSPEED_LIFT);
  g->frames = 0;
}

bool32 HarpuiaMinigame_Update(GameState* g) {
  HarpuiaMinigameState* s = &(g->scene).mg.harpuia;
  return (gHarpuiaMinigamePhases[s->phase])(g);
}

// 少し待って MISSION START のテロップを出し, それが消えたら次の phase へ進む, その間もスコアとハイスコアを描く
static bool32 HarpuiaMinigame_Phase0(GameState* g) {
  HarpuiaMinigameState* s = &(g->scene).mg.harpuia;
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
  memcpy(score, sHarpuiaMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 1, 0);
  total = s->crystals * 3 + s->hits * 5;
  TextPrinter_PrintMinigameScore(total, 10, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
  }
  memcpy(hiscore, sHarpuiaMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 0);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  return TRUE;
}

// 横スクロールを進め, 一定の間隔でメルネット (残り時間で消す), トゲの柱, エネルギー結晶を出し, スコアを描く, 残機が尽きたら次の phase へ進む
// 311 対 311 命令, 残差は 2 つ目のループで i が消えないこと, GCSE が s + 0x20 をループ内のコピーにし (loop.c の movable が not desirable), i * 4 の giv も not worth while で全部は削減されない, ほかはスクロール部分のレジスタ割り当て
// 試済: wrapped を if/else で受ける (採用), mellnets を関数またはループ 2 の手前でローカルに受ける (後者は削減されるが数え下げに反転する), ループ変数を分ける, continue, ポインタで回す, 未: Tier C の宣言順
NON_MATCH static bool32 HarpuiaMinigame_Phase1(GameState* g) {
#ifdef NONMATCHING_C
  HarpuiaMinigameState* s = &(g->scene).mg.harpuia;
  char score[6];
  char hiscore[9];
  u32 total;
  s32 i;
  bool8 wrapped;

  s->elapsed++;
  g->unk_0dc4.x += s->scrollSpeed;
  s->scrollX += s->scrollSpeed;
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

  if (s->player->mode[0] <= ENTITY_UPDATE && s->timer % g->unk_006 == 0 && s->scrollX < PIXEL(870)) {
    Coords32 c;
    g->unk_006 = RANDOM2(gGameState.save.rng) % 40 + 100;
    c.x = pZero2->pos.x + PIXEL(250);
    // IDIOM(plus-minus-n)
    c.y = PIXEL(208) + PIXEL((RANDOM2(gGameState.save.rng) & 0x1F) - 16);
    for (i = 0; i < 2; i++) {
      if (s->mellnets[i] == NULL) {
        Entity* e = (Entity*)CreateHarpuiaMinigameMellnet(s, &c, 0, FALSE);
        if (e != NULL) {
          e->renderPrio = 23;
          s->mellnets[i] = e;
          s->mellnetTimers[i] = 300;
        }
        break;
      }
    }
  }

  for (i = 0; i < 2; i++) {
    if (s->mellnets[i] != NULL) {
      if (s->mellnets[i]->mode[0] > ENTITY_UPDATE) {
        s->mellnets[i] = NULL;
        s->mellnetTimers[i] = 0;
      } else if (s->mellnetTimers[i] == 0 || --s->mellnetTimers[i] == 0) {
        Entity* e = s->mellnets[i];
        e->flags &= ~DISPLAY;
        e->flags &= ~FLIPABLE;
        EXIT_BODY(e);
        SET_ENEMY_ROUTINE(e, ENTITY_DISAPPEAR);
      }
    }
  }

  if (s->player->mode[0] <= ENTITY_UPDATE) {
    if (s->timer % 220 == 0) {
      Coords32 c;
      c.x = pZero2->pos.x + PIXEL(280), c.y = PIXEL(240);
      CreateMinigameSpikedPillar(s, &c, 0);
    }
    if (s->player->mode[0] <= ENTITY_UPDATE && s->timer % 160 == 0) {
      Coords32 c;
      c.x = pZero2->pos.x + PIXEL(280);
      // IDIOM(plus-minus-n)
      c.y = PIXEL(208) + PIXEL((RANDOM2(gGameState.save.rng) & 0x1F) - 16);
      CreateMinigameECrystal(s, &c, 0);
    }
  }

  memcpy(score, sHarpuiaMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 1, 0);
  total = s->crystals * 3 + s->hits * 5;
  TextPrinter_PrintMinigameScore(total, 10, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
    if (!s->newHiscore) {
      s->newHiscore = TRUE;
      PlaySound(SE_MINIGAME_HISCORE);
    }
  }
  memcpy(hiscore, sHarpuiaMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 0);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  if (s->life == 0) {
    s->phase++;
    s->step = 0;
  }
  return TRUE;
#else
  INCFUNC("asm/func/HarpuiaMinigame_Phase1.inc");
#endif
}

// GAME OVER を出して BGM を止め, 表示が消えてから少し待ってミニゲームを終える
static bool32 HarpuiaMinigame_Phase2(GameState* g) {
  HarpuiaMinigameState* s = &(g->scene).mg.harpuia;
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
      FadeOutBGM(BGM_HIGHSPEED_LIFT);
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
  memcpy(score, sHarpuiaMinigameScoreLabel, 6);
  TextPrinter_PrintJIS(score, 1, 0);
  total = s->crystals * 3 + s->hits * 5;
  TextPrinter_PrintMinigameScore(total, 10, 0);
  if (total > s->hiscore) {
    s->hiscore = total;
  }
  memcpy(hiscore, sHarpuiaMinigameHiScoreLabel, 9);
  TextPrinter_PrintJIS(hiscore, 15, 0);
  total = s->hiscore;
  TextPrinter_PrintMinigameScore(total, 27, 0);
  return TRUE;
}

// 0x080FAFC0
bool32 HarpuiaMinigame_Exit(GameState* g) {
  HarpuiaMinigameState* s = &(g->scene).mg.harpuia;
  if (s->step == 0) {
    s->timer = 2;
    s->step++;
    return TRUE;
  }
  if (s->step == 1) {
    if ((s->timer <= 0 || (--(s->timer) <= 0))) {
      if (s->hiscore > gSystemSaveData.minigameHiscores[MINIGAME_HARPUIA]) {
        gSystemSaveData.minigameHiscores[MINIGAME_HARPUIA] = s->hiscore;
        SystemData_Save();
      }
      return FALSE;
    }
  }
  return TRUE;
}

static char sHarpuiaMinigameScoreLabel[] = "SCORE";
static char sHarpuiaMinigameHiScoreLabel[] = "HI-SCORE";
