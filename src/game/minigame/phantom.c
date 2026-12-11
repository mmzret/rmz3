#include "entity.h"
#include "game.h"
#include "game/minigame.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "input.h"
#include "player/minigame.h"
#include "random.h"
#include "sound.h"
#include "text.h"
#include "vfx.h"
#include "vfx/telop.h"
#include "world.h"

// ファントムのミニゲーム "しゅりけんでニンニン"
// 十字手裏剣から十字手裏剣へとジャンプして進む
// 障害物に触れると1ミス, プレイヤーの残機は3 (3回ミスしたら終了, ただし落下死は即ゲームオーバー)

static char sPhantomMinigameScoreLabel[] = "SCORE";
static char sPhantomMinigameHiScoreLabel[] = "HI-SCORE";

void PhantomMinigame_DrawScores(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;

  TextPrinter_PrintJIS(sPhantomMinigameScoreLabel, 1, 0);
  TextPrinter_PrintMinigameScore(s->score, 12, 0);
  TextPrinter_PrintJIS(sPhantomMinigameHiScoreLabel, 15, 0);
  TextPrinter_PrintMinigameScore(s->hiscore, 28, 0);
}

void CreateStillMgNinjaStar(PhantomMinigameState* s, s32 x, s32 y);
void CreateIronStar(PhantomMinigameState* s, s32 x, s32 y);
void CreateOrbitingMgNinjaStar(PhantomMinigameState* s, s32 x, s32 y, bool8 clockwise);

static bool32 PhantomMinigame_Phase0(GameState* g);
static bool32 PhantomMinigame_Phase1(GameState* g);
static bool32 PhantomMinigame_Phase2(GameState* g);

const MinigameFunc gPhantomMinigamePhases[3] = {
    PhantomMinigame_Phase0,
    PhantomMinigame_Phase1,
    PhantomMinigame_Phase2,
};

// ミサイル工場のマップと使う絵を読み込み, 残機の顔アイコンとファントムと最初の手裏剣を出して状態を初期化する
void PhantomMinigame_Init(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;
  Coords32* center = &g->unk_0dc4;
  s32 i;

  center->x = PIXEL(2520), center->y = PIXEL(1520);
  World_Reset(ST_MISSILE_FACTORY, center);

  s->scrollDx = 0;
  s->scrollX = 0;
  s->starDist = PIXEL(80);
  s->starInterval = PIXEL(160);
  s->starCount = 1;
  s->ironDist = PIXEL(80);
  s->ironInterval = PIXEL(160);
  s->starY = s->phantom->pos.y + PIXEL(16);
  s->starSpeed = 0x100;
  s->score = 0;
  s->prevScore = 0;
  s->hiscore = gSystemSaveData.minigameHiscores[MINIGAME_PHANTOM];
  s->scoreDist = 0;
  s->life = 3;
  s->phase = 0, s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
  s->gameOver = FALSE;
  s->newHiscore = FALSE;
  s->iconViewport.center.x = 0, s->iconViewport.center.y = 0;
  s->iconViewport.topLeft.x = 0, s->iconViewport.topLeft.y = 0;
  s->iconViewport.offset.x = 0, s->iconViewport.offset.y = 0;
  for (i = 0; i < 3; i++) {
    CreatePhantomIcon(&s->icons[i], &s->iconCoords[i], 1, 640);
    s->iconCoords[i].x = PIXEL(220) - PIXEL(18) * i;
    s->iconCoords[i].y = PIXEL(142);
    s->icons[i].oam.paletteNum = 6;
    s->icons[i].oam.priority = 0;
  }

  LOAD_OBJECT_GRAPHIC(OM000_COMMON_FX);
  LOAD_OBJECT_GRAPHIC(OM134_NINJA_STAR);
  LOAD_OBJECT_GRAPHIC(OM045_MINE);
  LOAD_OBJECT_GRAPHIC(OM160_PHANTOM_ICON);

  s->phantom = CreatePlayerPhantom(s, PIXEL(2520), PIXEL(1520));
  CreateStillMgNinjaStar(s, PIXEL(2520), PIXEL(1528));
  CreateOrbitingMgNinjaStar(s, s->phantom->pos.x + PIXEL(80), s->phantom->pos.y + PIXEL(16), FALSE);
  PlayBGM(BGM_OMEGA_MISSILE);
}

// 今の phase を進め, スコアを 99999 で止め, スコアが増えたときとハイスコアを超えたときに音を鳴らしてスコアと残機の顔を描く
bool32 PhantomMinigame_Update(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;
  bool32 ret = (gPhantomMinigamePhases[s->phase])(g);
  s32 i;
  if (s->score > 99999) {
    s->score = 99999;
  }
  if (s->score > s->hiscore) {
    if (!s->newHiscore) {
      s->newHiscore = TRUE;
      PlaySound(SE_MINIGAME_HISCORE);
    } else {
      PlaySound(SE_MINIGAME_SCORE);
    }
    s->hiscore = s->score;
  } else if (s->prevScore != s->score) {
    PlaySound(SE_MINIGAME_SCORE);
  }
  s->prevScore = s->score;
  PhantomMinigame_DrawScores(g);
  for (i = 0; i < s->life; i++) {
    PhantomIconSprite* icon = &s->icons[i];
    (icon->node.fn)(&icon->node, &s->iconViewport);
  }
  return ret;
}

// 少し待って MISSION START のテロップを出し, それが消えたら次の phase へ進む, その間は入力を 0 にしておく
static bool32 PhantomMinigame_Phase0(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;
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
      PlaySound(SE_CUTSCENE);
      s->alert = CreateTelop(TELOP_MISSION_START);
      s->step++;
      FALLTHROUGH;
    }
    case 3: {
      if (s->alert->mode[0] > ENTITY_UPDATE) {
        s->phase++;
        s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
      }
      break;
    }
  }
  s->input = 0;
  s->pressed = 0;
  return TRUE;
}

// ファントムが画面の中心より右へ進んだ分だけ画面を流し, 進んだ距離に応じて鉄球と回る手裏剣を出してスコアを増やす, 落ちるか残機が尽きたら次の phase へ進む
static bool32 PhantomMinigame_Phase1(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;
  s->input = gInput[0].held;
  s->pressed = gInput[0].pressed;
  if (s->phantom->pos.x > g->unk_0dc4.x) {
    s->scoreDist += s->phantom->pos.x - g->unk_0dc4.x;
    s->scrollX += s->phantom->pos.x - g->unk_0dc4.x;
    s->starDist += s->phantom->pos.x - g->unk_0dc4.x;
    s->ironDist += s->phantom->pos.x - g->unk_0dc4.x;
    if (s->ironDist >= s->ironInterval) {
      s->ironInterval -= PIXEL(1);
      if (s->ironInterval < PIXEL(60)) {
        s->ironInterval = PIXEL(60);
      }
      CreateIronStar(s, s->scrollX + PIXEL(2672), PIXEL(1488) + (RANDOM(gRng) % PIXEL(64)));
      s->ironDist = 0;
    }
    if (s->starDist >= s->starInterval) {
      s->starSpeed++;
      if (s->starSpeed > 0x200) {
        s->starSpeed = 0x200;
      }
      s->starInterval -= PIXEL(1);
      if (s->starInterval < PIXEL(80)) {
        s->starInterval = PIXEL(80);
      }
      // IDIOM(plus-minus-n)
      s->starY += JITTER(gRng, PIXEL(32));
      if (s->starY < PIXEL(1504)) {
        s->starY = PIXEL(1504);
      }
      if (s->starY > PIXEL(1584)) {
        s->starY = PIXEL(1584);
      }
      CreateOrbitingMgNinjaStar(s, s->scrollX + PIXEL(2672), s->starY, FALSE);
      s->starCount++;
      s->starDist = 0;
    }
    if (s->scrollX % PIXEL(240) < s->scrollX) {
      s->scrollDx = -PIXEL(240);
    } else {
      s->scrollDx = 0;
    }
    s->scrollX = s->scrollX % PIXEL(240);
    g->unk_0dc4.x = PIXEL(2520);
    g->unk_0dc4.x += s->scrollX;
    if (s->scoreDist > PIXEL(16)) {
      s->scoreDist -= PIXEL(16);
      s->score++;
    }
  } else {
    s->scrollDx = 0;
  }
  if (s->phantom->pos.y > PIXEL(1680) || s->life == 0) {
    s->gameOver = TRUE;
    s->phase++;
    s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
  }
  return TRUE;
}

// BGM を止めて GAME OVER を出し, 表示が消えてから少し待ってミニゲームを終える
static bool32 PhantomMinigame_Phase2(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;
  s->input = 0;
  s->pressed = 0;
  switch (s->step) {
    case 0: {
      FadeOutBGM(BGM_OMEGA_MISSILE);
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
        return FALSE;
      }
      break;
    }
  }
  return TRUE;
}

bool32 PhantomMinigame_Exit(GameState* g) {
  PhantomMinigameState* s = &(g->scene).mg.phantom;
  gSystemSaveData.minigameHiscores[MINIGAME_PHANTOM] = s->hiscore;
  SystemData_Save();
  return FALSE;
}
