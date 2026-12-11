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

// ファーブニルのミニゲーム "どろぼうウツウツ"
// 敵(src/enemy/carry_arm.c)が積んであるコンテナを持ち去ろうとするので、その前に敵を撃墜する
// 1つでもコンテナを持ち去られると終了 (つまり、プレイヤーの残機は1)

struct CarryArm* CreateCarryArm(FefnirMinigameState* state, Entity* cargo, s32 x, s32 y, u8 n);
struct CarryArm* CreateCarryArmCargo(FefnirMinigameState* state, s32 x, s32 y);

static char sFefnirMinigameScoreLabel[] = "SCORE";
static char sFefnirMinigameHiScoreLabel[] = "HI-SCORE";

void FefnirMinigame_DrawScores(GameState* g) {
  FefnirMinigameState* s = &(g->scene).mg.fefnir;

  TextPrinter_PrintJIS(sFefnirMinigameScoreLabel, 1, 0);
  TextPrinter_PrintMinigameScore(s->score, 12, 0);
  TextPrinter_PrintJIS(sFefnirMinigameHiScoreLabel, 15, 0);
  TextPrinter_PrintMinigameScore(s->hiscore, 28, 0);
}

static bool32 FefnirMinigame_Phase0(GameState* g);
static bool32 FefnirMinigame_Phase1(GameState* g);
static bool32 FefnirMinigame_Phase2(GameState* g);

const MinigameFunc gFefnirMinigamePhases[3] = {
    FefnirMinigame_Phase0,
    FefnirMinigame_Phase1,
    FefnirMinigame_Phase2,
};

// 夕闇の砂漠のマップと使う絵を読み込み, ファーブニルと 4 つの荷物を出して状態を初期化する
// 198 対 197 命令, 残差は reload が残す使わないスタック 4 バイトと, 最後の cargoLost の書き込みで g のレジスタを使い回さないことだけ, LOAD_OBJECT_GRAPHIC の中身を変えてもこの 2 つは動かない
// 試済: center を外す, s を g 経由に, 宣言の順番, 配列の添字の形, ofs を持たない形, CreatePlayerFefnir に &(g->scene).mg, s を使う直前で代入, LOAD_OBJECT_GRAPHIC の候補 (別々のマクロ, inline 関数, アドレスの書き方, 番号を一時変数に受ける形)
NON_MATCH void FefnirMinigame_Init(GameState* g) {
#ifdef NONMATCHING_C
  FefnirMinigameState* s = &(g->scene).mg.fefnir;
  Coords32* center = &g->unk_0dc4;

  center->x = PIXEL(9960), center->y = PIXEL(544);
  World_Reset(ST_TWILIGHT_DESERT, center);

  LOAD_OBJECT_GRAPHIC(OM000_COMMON_FX);
  LOAD_OBJECT_GRAPHIC(OM033_FEFNIR_FIREBALL);
  LOAD_OBJECT_GRAPHIC(OM034_CARRYARM);
  LOAD_OBJECT_GRAPHIC(OM035_CONTAINER);

  CreatePlayerFefnir((MinigameState*)s, PIXEL(9960), PIXEL(544));
  s->cargos[0] = (Entity*)CreateCarryArmCargo(s, PIXEL(9879), PIXEL(544));
  s->cargos[1] = (Entity*)CreateCarryArmCargo(s, PIXEL(9933), PIXEL(544));
  s->cargos[2] = (Entity*)CreateCarryArmCargo(s, PIXEL(9987), PIXEL(544));
  s->cargos[3] = (Entity*)CreateCarryArmCargo(s, PIXEL(10041), PIXEL(544));

  s->spawnTimer = (RANDOM(gRng) & 0x1F) + 48;
  s->waves = 0;
  s->phase = 0, s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
  s->score = 0;
  s->prevScore = 0;
  s->hiscore = gSystemSaveData.minigameHiscores[MINIGAME_FEFNIR];
  s->newHiscore = FALSE;
  s->cargoLost = FALSE;
  PlayBGM(BGM_MIDDLE_BOSS);
#else
  INCFUNC("asm/func/FefnirMinigame_Init.inc");
#endif
}

// 今の phase を進め, スコアを 99999 で止め, スコアが増えたときとハイスコアを超えたときに音を鳴らしてスコアを描く
bool32 FefnirMinigame_Update(GameState* g) {
  FefnirMinigameState* s = &(g->scene).mg.fefnir;
  bool32 ret = (gFefnirMinigamePhases[s->phase])(g);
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
  FefnirMinigame_DrawScores(g);
  return ret;
}

// 少し待って MISSION START のテロップを出し, それが消えたら次の phase へ進む, その間は入力を 0 にしておく
static bool32 FefnirMinigame_Phase0(GameState* g) {
  FefnirMinigameState* s = &(g->scene).mg.fefnir;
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

// 入力を写し, 荷物が 1 つでも持ち去られたら次の phase へ進む, 間隔を空けて残っている荷物を狙うキャリーアームを出す
static bool32 FefnirMinigame_Phase1(GameState* g) {
  FefnirMinigameState* s = &(g->scene).mg.fefnir;
  s32 i, j;

  s->input = gInput[0].held;
  s->pressed = gInput[0].pressed;

  j = FALSE;
  for (i = 0; i < 4; i++) {
    if (s->cargos[i] != NULL && s->cargos[i]->mode[0] > ENTITY_UPDATE) {
      s->cargos[i] = NULL;
      j = TRUE;
    }
  }
  if (j) {
    s->cargoLost = TRUE;
    s->phase++;
    s->step = 0, s->unk_02 = 0, s->unk_03 = 0;
  }

  if (s->spawnTimer == 0) {
    s->spawnTimer = (RANDOM(gRng) & 0x1F) + 48 - (s->waves >> 3);
    j = RANDOM(gRng) & 3;
    for (i = j; i < j + 4; i++) {
      if (s->cargos[i % 4] != NULL) {
        CreateCarryArm(s, s->cargos[i % 4], PIXEL(9960), PIXEL(448), RANDOM(gRng) & 1);
        break;
      }
    }
    if (s->waves < 255) {
      s->waves++;
    }
  }
  s->spawnTimer--;
  return TRUE;
}

// BGM を止めて GAME OVER を出し, 表示が消えてから少し待ってミニゲームを終える
static bool32 FefnirMinigame_Phase2(GameState* g) {
  FefnirMinigameState* s = &(g->scene).mg.fefnir;
  s->input = 0;
  s->pressed = 0;
  switch (s->step) {
    case 0: {
      FadeOutBGM(BGM_MIDDLE_BOSS);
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
      s->timer--;
      if (gGameState.frames == 32) {
        return FALSE;
      }
      break;
    }
  }
  return TRUE;
}

bool32 FefnirMinigame_Exit(GameState* g) {
  FefnirMinigameState* s = &(g->scene).mg.fefnir;
  gSystemSaveData.minigameHiscores[MINIGAME_FEFNIR] = s->hiscore;
  SystemData_Save();
  return FALSE;
}
