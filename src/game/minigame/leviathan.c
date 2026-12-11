#include "enemy/minigame/leviathan.h"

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

// レヴィアタンのミニゲーム "さかなツクツク"
// 制限時間以内にどれだけスコアを稼げるか
// 海の中を、敵(メカニロイド) と 生物(魚や蟹) が泳いでいるので敵だけを攻撃していく
// 敵を倒せば制限時間が増え, 生物を攻撃すると制限時間が減る
// 9体コンボを決めると得点が高い敵が出現する (敵を画面外に逃したり, 生物を攻撃するとコンボが途切れる)

static char sLeviathanMinigameScoreLabel[] = "SCORE";
static char sLeviathanMinigameHiScoreLabel[] = "HI-SCORE";
static char sLeviathanMinigameTimeLeftLabel[] = "REST 0'00";

// 0x080FB550
void LeviathanMinigame_DrawScores(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;

  TextPrinter_PrintJIS(sLeviathanMinigameScoreLabel, 1, 0);
  TextPrinter_PrintMinigameScore(s->score, 12, 0);
  TextPrinter_PrintJIS(sLeviathanMinigameHiScoreLabel, 15, 0);
  TextPrinter_PrintMinigameScore(s->hiscore, 28, 0);
}

static bool32 LeviathanMinigame_Phase0(GameState* g);
static bool32 LeviathanMinigame_Phase1(GameState* g);
static bool32 LeviathanMinigame_Phase2(GameState* g);

const MinigameFunc gLeviathanMinigamePhases[3] = {
    LeviathanMinigame_Phase0,
    LeviathanMinigame_Phase1,
    LeviathanMinigame_Phase2,
};

// 出す生き物の種類 (タイ, エンゼルフィッシュ, 魚の群れ) を乱数で引く表
static const u8 sCreatureKinds[16] = {
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_FISH_SCHOOL,
    LVMG_FISH_SCHOOL,
};

// Phase1 で出す種類 (多くはシャークシール, ときどき生き物) を乱数で引く表
static const u8 sSpawnKinds[16] = {
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SHARKSEAL,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_SEA_BREAM,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_ANGEL_FISH,
    LVMG_FISH_SCHOOL,
};

// 画面の下に残り時間を "REST m'ss" の形で描く
static void LeviathanMinigame_DrawTimeLeft(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;

  TextPrinter_PrintJIS(sLeviathanMinigameTimeLeftLabel, 10, 19);
  TextPrinter_PrintMinigameScore((s->timeLeft / 60) % 60, 18, 19);
  TextPrinter_PrintMinigameScore(s->timeLeft / 3600, 15, 19);
}

// 一定の間隔で, 海の生き物を画面の左右どちらかの端から出す
static void LeviathanMinigame_SpawnCreature(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  if (--s->spawnTimer == 0) {
    s->spawnTimer = s->spawnInterval;
    CreateLeviathanMinigameEnemy(s, RANDOM(gRng) % PIXEL(80) + PIXEL(1008), RANDOM(gRng) & 1, sCreatureKinds[RANDOM(gRng) & 0xF]);
  }
}

// 2 つの間隔で敵を出す (片方は表から引いた種類, もう片方はシャークシール), コンボが 9 を超えていれば代わりにメカ貝を出す
static void LeviathanMinigame_SpawnEnemies(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  if (--s->spawnTimer == 0) {
    s->spawnTimer = s->spawnInterval;
    if (s->shellCombo > 8) {
      s->shellCombo = 0;
      CreateLeviathanMinigameEnemy(s, RANDOM(gRng) % PIXEL(40) + PIXEL(1060), RANDOM(gRng) & 1, LVMG_SHELLUNO);
    } else {
      CreateLeviathanMinigameEnemy(s, RANDOM(gRng) % PIXEL(80) + PIXEL(1008), RANDOM(gRng) & 1, sSpawnKinds[RANDOM(gRng) & 0xF]);
    }
  }
  if (--s->sharksealTimer == 0) {
    s->sharksealTimer = s->sharksealInterval;
    if (s->shellCombo > 8) {
      s->shellCombo = 0;
      CreateLeviathanMinigameEnemy(s, RANDOM(gRng) % PIXEL(40) + PIXEL(1060), RANDOM(gRng) & 1, LVMG_SHELLUNO);
    } else {
      CreateLeviathanMinigameEnemy(s, RANDOM(gRng) % PIXEL(80) + PIXEL(1008), RANDOM(gRng) & 1, LVMG_SHARKSEAL);
    }
  }
}

// 氷の前線基地のマップと使う絵を読み込み, レヴィアタンとカニを出して状態を初期化する (残り時間 30 秒)
void LeviathanMinigame_Init(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  Coords32* center = &g->unk_0dc4;

  center->x = PIXEL(360), center->y = PIXEL(1040);
  World_Reset(ST_ICE_BASE, center);

  LOAD_OBJECT_GRAPHIC(OM000_COMMON_FX);
  LOAD_OBJECT_GRAPHIC_EX(OM053_SHELLUNO, 359, 0);
  LOAD_OBJECT_GRAPHIC_EX(OM024_SHARKSEAL_X, 405, 2);
  LOAD_OBJECT_GRAPHIC_EX(OM239_ANGEL_FISH, 640, 0);
  LOAD_OBJECT_GRAPHIC_EX(OM240_SEA_BREAM, 679, 2);
  LOAD_OBJECT_GRAPHIC_EX(OM241_CRAB, 728, 2);
  LOAD_OBJECT_GRAPHIC_EX(OM242_FISH_SCHOOL, 748, 5);

  s->player = CreatePlayerLeviathan(s, PIXEL(360), PIXEL(988));
  s->crab = CreateLeviathanMinigameCrab(s, RANDOM(gRng) & 1);
  s->spawnTimer = s->spawnInterval = 60;
  s->sharksealTimer = s->sharksealInterval = 180;
  s->timeLeft = 1800;
  s->hitStop = 0;
  s->combo = 0;
  s->streak = 0;
  s->shellCombo = 0;
  s->timeUp = FALSE;
  s->score = 0;
  s->prevScore = 0;
  s->hiscore = gSystemSaveData.minigameHiscores[MINIGAME_LEVIATHAN];
  s->phase = 0, s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
  s->newHiscore = FALSE;
  PlayBGM(BGM_LIBRARY);
  PlaySound(SE_IN_SEA);
}

// 今の phase を進めて残り時間を描き, スコアを 0..99999 に収め, スコアが増えたときとハイスコアを超えたときに音を鳴らしてスコアを描く
bool32 LeviathanMinigame_Update(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  bool32 ret = (gLeviathanMinigamePhases[s->phase])(g);
  LeviathanMinigame_DrawTimeLeft(g);
  if (s->score < 0) {
    s->score = 0;
  } else if (s->score > 99999) {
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
  LeviathanMinigame_DrawScores(g);
  return ret;
}

// 少し待って MISSION START のテロップを出し, それが消えたら次の phase へ進む, その間も生き物は泳がせる
static bool32 LeviathanMinigame_Phase0(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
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
  LeviathanMinigame_SpawnCreature(g);
  return TRUE;
}

// 入力を写して敵とカニを出し, 残り時間 (上限 3 分) を減らして 0 になったら次の phase へ進む, 敵を倒した直後は hitStop の間だけ止める
static bool32 LeviathanMinigame_Phase1(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  s->input = gInput[0].held;
  s->pressed = gInput[0].pressed;
  if (s->hitStop != 0) {
    s->hitStop--;
  } else {
    if (s->crab == NULL || s->crab->mode[0] > ENTITY_UPDATE) {
      s->crab = CreateLeviathanMinigameCrab(s, RANDOM(gRng) & 1);
    }
    LeviathanMinigame_SpawnEnemies(g);
  }
  if (s->timeLeft > 10800) {
    s->timeLeft = 10800;
  }
  if (s->timeLeft == 0 || --s->timeLeft <= 0) {
    s->phase++;
    s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
    s->timeUp = TRUE;
    s->timeLeft = 0;
  }
  return TRUE;
}

// BGM を止めて GAME OVER を出し, 表示が消えてから少し待って海の音を止めてミニゲームを終える, その間も生き物は泳がせる
static bool32 LeviathanMinigame_Phase2(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  s->input = 0;
  s->pressed = 0;
  if (s->hitStop != 0) {
    s->hitStop--;
  }
  LeviathanMinigame_SpawnCreature(g);
  if (s->timeLeft > 10800) {
    s->timeLeft = 10800;
  }
  if (s->timeLeft <= 0) {
    s->timeLeft = 0;
  }
  switch (s->step) {
    case 0: {
      FadeOutBGM(BGM_LIBRARY);
      PlaySound(SE_LEVIATHAN_DAMAGE);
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
        StopSound(SE_IN_SEA);
        return FALSE;
      }
      break;
    }
  }
  return TRUE;
}

bool32 LeviathanMinigame_Exit(GameState* g) {
  LeviathanMinigameState* s = &(g->scene).mg.leviathan;
  gSystemSaveData.minigameHiscores[MINIGAME_LEVIATHAN] = s->hiscore;
  SystemData_Save();
  return FALSE;
}
