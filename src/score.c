#include "score.h"

#include "game.h"
#include "global.h"

MissionScore gScore;

// codenamePrefix
#define CODENAME_NO_PREFIX 0
#define FLAWLESS_01 1     // カンゼンシュギの
#define TRAITOR 2         // ウラギリの
#define GOD_SPEED 3       // ハヤテの
#define LIGHTNING 4       // イダテンの
#define SLUGGISH 5        // ドンソクの
#define RUTHLESS 6        // レイケツ
#define FLAWLESS_07 7     // ムキズの
#define WOUNDED 8         // キズダラケの
#define IMMORTAL 9        // フジミの
#define CODENAME_DISK 10  // ディスク
#define CODENAME_ELF 11   // エルフ

// codenameSuffix
#define WARRIOR 0         // センシ
#define HERO 1            // ユウシャ
#define VALIANT 2         // エイユウ
#define SAVIOR 3          // キュウセイシュ
#define REDEEMER 4        // ゴッド
#define GUNMAN 5          // ガンマン
#define SHOOTER 6         // シューター
#define SNIPER 7          // スナイパー
#define EDGE 8            // ケンシ
#define EDGE_BOY 9        // ケンキャク
#define EDGE_MAN 10       // ケンセイ
#define STABBER 11        // スタッバー
#define PENETRATOR 12     // ペネトレーター
#define ROD_MASTER 13     // ロッドマスター
#define RIPPER 14         // リッパー
#define SLASHER 15        // スラッシャー
#define SHIELD_MASTER 16  // シールドマスター
#define KILLER 17         // キラー
#define COLLECTOR 18      // コレクター
#define BREEDER 19        // ブリーダー

// プレイヤーのスコアに関することがメイン

// 0x080196E4
void TotalScore_Clear(TotalScore* p) {
  s32 i;
  p->extraLife = 2;
  p->rank = RANK_F;
  p->codenameSuffix = WARRIOR;
  p->prevCodenameSuffix = 0;
  p->clearCodenameSuffix = WARRIOR;
  p->codenamePrefix = CODENAME_NO_PREFIX;
  p->pad_05 = 0;
  p->clearCodenamePrefix = CODENAME_NO_PREFIX;
  p->allElvesCollected = 0;
  p->allElvesBred = 0;
  p->allDisksFound = 0;
  p->scoreSum = 0;
  p->playTime = 0;
  p->clearCount = 0, p->unusedClearCount = 0;
  p->unk_12 = 0;
  p->lastStage = 0;
  p->clearedMissions = 0, p->unusedClearedMissions = 0;
  p->unk_1c = 0;
  p->fusionCount = 0;
  for (i = 0; i < 20; i++) p->suffixCounts[i] = 0;
  for (i = 0; i < 8; i++) p->suffixIdx[i] = 0;
  for (i = 0; i < 16; i++) p->prefixCounts[i] = 0;
}

// 0x08019758
void MissionScore_Reset(u8 stageID, TotalScore* total_score) {
  gScore.total = total_score;
  gScore.stageID = stageID;
  gScore.resultScore = 0;
  gScore.unk_06 = 0;
  gScore.missionPoint = 20;
  gScore.clearTime = 0;
  gScore.enemyCount = 0;
  gScore.totalDamage = 0;
  gScore.retryCount = 0;
  gScore.elfPenalty = 0;
  gScore.eachScore[0] = gScore.eachScore[1] = gScore.eachScore[2] = gScore.eachScore[3] = gScore.eachScore[4] = gScore.eachScore[5] = 0;
  gScore.weaponCount[0] = gScore.weaponCount[1] = gScore.weaponCount[2] = gScore.weaponCount[3] = 0;
}

static void unused_08019790(void) {}

static const s32 gClearTimeTable[17] = {0, 130, 220, 220, 210, 240, 200, 200, 180, 200, 220, 340, 180, 260, 300, 250, 700};
static const s32 gEnemyCountTable[17] = {0, 20, 40, 25, 50, 40, 45, 50, 30, 45, 35, 40, 30, 25, 80, 40, 35};

static const s32 sRankBorder[7] = {
    [RANK_F] = 46,
    [RANK_E] = 56,
    [RANK_D] = 66,
    [RANK_C] = 76,
    [RANK_B] = 86,
    [RANK_A] = 96,
    [RANK_S] = 65535,
};

// clang-format off
const u8 gCodeNameSuffixs[6][8] = {
    /* Rank S */ [0] = { WARRIOR, HERO, HERO, VALIANT, VALIANT, SAVIOR, SAVIOR, REDEEMER },
    /* Buster */ [1] = { WARRIOR, GUNMAN, GUNMAN, SHOOTER, SHOOTER, SNIPER, SNIPER, SNIPER },
    /* Saber  */ [2] = { WARRIOR, EDGE, EDGE, EDGE_BOY, EDGE_BOY, EDGE_MAN, EDGE_MAN, EDGE_MAN },
    /* Rod    */ [3] = { WARRIOR, STABBER, STABBER, PENETRATOR, PENETRATOR, ROD_MASTER, ROD_MASTER, ROD_MASTER },
    /* Shield */ [4] = { WARRIOR, RIPPER, RIPPER, SLASHER, SLASHER, SHIELD_MASTER, SHIELD_MASTER, SHIELD_MASTER },
    /* ???    */ [5] = {},
};
// clang-format on

static void TotalScore_UpdateCodename(void);

// ミッションクリア時に項目ごとの点数と合計点を計算し, ランクと称号を決めて, バスター縛りとセイバー縛りの判定を更新する
void CalcMissionScore(void) {
  s32 value;
  s32 average;

  (gScore.total)->clearCount++;
  (gScore.total)->clearedMissions |= 1 << gScore.stageID;
  (gScore.total)->lastStage = gScore.stageID;
  gScore.eachScore[0] = gScore.missionPoint;
  (gScore.total)->unusedClearCount++;
  (gScore.total)->unusedClearedMissions |= 1 << gScore.stageID;

  value = (gScore.clearTime / 60) - gClearTimeTable[gScore.stageID];
  if (value <= 0) {
    gScore.eachScore[1] = 20;
  } else if (value < 200) {
    gScore.eachScore[1] = 20 - (value + 9) / 10;
  } else {
    gScore.eachScore[1] = 0;
  }

  value = gScore.enemyCount / (gScore.retryCount + 1);
  if (value == 0) {
    gScore.eachScore[2] = 0;
  } else {
    value = (gEnemyCountTable[gScore.stageID] * 10) / value;
    if (value <= 10) {
      gScore.eachScore[2] = 15;
    } else if (value > 24) {
      gScore.eachScore[2] = 0;
    } else {
      gScore.eachScore[2] = 25 - value;
    }
  }

  value = gScore.totalDamage;
  if (value == 0) {
    gScore.eachScore[3] = 15;
  } else if (value > 90) {
    gScore.eachScore[3] = 0;
  } else {
    gScore.eachScore[3] = 15 - ((value - 1) / 6);
  }

  value = gScore.retryCount;
  if (value == 0) {
    gScore.eachScore[4] = 15;
  } else if (value > 4) {
    gScore.eachScore[4] = 0;
  } else {
    gScore.eachScore[4] = 15 - (value * 3);
  }

  value = 15 - gScore.elfPenalty;
  if (value < -100) {
    gScore.eachScore[5] = -100;
  } else {
    gScore.eachScore[5] = value;
  }

  gScore.resultScore = gScore.eachScore[0] + gScore.eachScore[1] + gScore.eachScore[2] + gScore.eachScore[3] + gScore.eachScore[4] + gScore.eachScore[5];
  (gScore.total)->scoreSum += gScore.resultScore;

  average = (gScore.total)->scoreSum / (gScore.total)->clearCount;
  for (value = 0; average >= sRankBorder[value]; value++) {
  }
  (gScore.total)->rank = value;
  TotalScore_UpdateCodename();

  if ((gScore.weaponCount[1] != 0) || (gScore.weaponCount[2] != 0) || (gScore.weaponCount[3] != 0)) {
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_BUSTER_ONLY);
  }
  if ((gScore.weaponCount[0] != 0) || (gScore.weaponCount[2] != 0) || (gScore.weaponCount[3] != 0)) {
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_SABER_ONLY);
  }
}

void MissionScore_AddDamage(u16 damage) {
  if ((damage < 65) && (gScore.totalDamage + damage < 10000)) {
    gScore.totalDamage += damage;
  }
}

// ミッションの成績から称号 (前半と後半) を決め, ストーリークリア時の称号も決め直す
// RESIDUAL
// 残差: 武器の使用回数の合計の最初の足し算のオペランド順のみ (原典は weaponCount[1] + weaponCount[0], 読み込みは [0] が先)
// 試済: 主武器を専用の変数にすると GCSE がループの前後の weapon<<16 をまとめて 42 か所ずれるので i と共用, 合計の書き方 (宣言の位置, 括弧, 累積, 閾値の変数, 比較の向き, 型), WEAPON_COUNT マクロ (score ポインタ経由 / &gScore)
// 未: expand_binop で入れ替わる形 (第 1 オペランドがレジスタでない) になる書き方
NON_MATCH static void TotalScore_UpdateCodename(void) {
#ifdef NONMATCHING_C
  s16 i, j;
  TotalScore* p = gScore.total;
  u8 rank = p->rank;
  u8 groupCounts[6];
  u8 groupOrder[6];

  // 今回のミッションの項目ごとの点数で称号の前半を決める
  if (gScore.eachScore[1] >= 20) {
    p->codenamePrefix = LIGHTNING;
  } else if (gScore.eachScore[1] >= 18) {
    p->codenamePrefix = GOD_SPEED;
  } else if (gScore.eachScore[1] == 0) {
    p->codenamePrefix = SLUGGISH;
  } else if (gScore.eachScore[2] == 15 && gEnemyCountTable[gScore.stageID] * 10 / (gScore.enemyCount / (gScore.retryCount + 1)) <= 5) {
    p->codenamePrefix = RUTHLESS;
  } else if (gScore.eachScore[3] >= 14) {
    p->codenamePrefix = FLAWLESS_07;
  } else if (gScore.eachScore[3] <= 5) {
    p->codenamePrefix = WOUNDED;
  } else if (gScore.eachScore[4] == 15) {
    p->codenamePrefix = IMMORTAL;
  } else if (gScore.eachScore[0] == 20) {
    p->codenamePrefix = FLAWLESS_01;
  } else if (gScore.eachScore[0] == 0) {
    p->codenamePrefix = TRAITOR;
  } else {
    p->codenamePrefix = CODENAME_NO_PREFIX;
  }

  // i に称号の後半の系統 (gCodeNameSuffixs の行) を入れる, S ランクなら前半は付けない
  if (rank == RANK_S) {
    i = 0;
    p->codenamePrefix = CODENAME_NO_PREFIX;
  } else {
    // 使用回数が全体の 7 割以上の武器を主武器とし, その系統にする, どの武器も届かなければ 5
    s32 total = gScore.weaponCount[0] + gScore.weaponCount[1] + gScore.weaponCount[2] + gScore.weaponCount[3];
    if (gScore.weaponCount[0] >= total * 7 / 10) {
      i = 1;
    } else if (gScore.weaponCount[1] >= total * 7 / 10) {
      i = 2;
    } else if (gScore.weaponCount[2] >= total * 7 / 10) {
      i = 3;
    } else if (gScore.weaponCount[3] >= total * 7 / 10) {
      i = 4;
    } else {
      i = 5;
    }
  }

  // 同じ系統が続いた回数だけ後半の段階を上げ, 他の系統は段階を戻す
  p->prevCodenameSuffix = p->codenameSuffix;
  for (j = 0; j < 6; j++) {
    if (j != i) {
      p->suffixIdx[j] = 0;
    } else if (p->suffixIdx[j] < 7) {
      p->suffixIdx[j]++;
    }
  }
  p->codenameSuffix = gCodeNameSuffixs[i][p->suffixIdx[i]];
  // 今回付いた称号を, これまでに付いた回数に数える
  p->suffixCounts[p->codenameSuffix]++;
  p->prefixCounts[p->codenamePrefix]++;

  // ストーリークリア時の前半は, これまでに一番多く付いた前半にする
  p->clearCodenamePrefix = CODENAME_NO_PREFIX;
  for (i = 0; i < 10; i++) {
    if (p->prefixCounts[p->clearCodenamePrefix] < p->prefixCounts[i]) {
      p->clearCodenamePrefix = i;
    }
  }

  // これまでに付いた後半を系統ごとに数え, 多い順に並べる
  groupCounts[0] = p->suffixCounts[1] + p->suffixCounts[2] + p->suffixCounts[3] + p->suffixCounts[4];
  groupCounts[1] = p->suffixCounts[5] + p->suffixCounts[6] + p->suffixCounts[7];
  groupCounts[2] = p->suffixCounts[8] + p->suffixCounts[9] + p->suffixCounts[10];
  groupCounts[3] = p->suffixCounts[11] + p->suffixCounts[12] + p->suffixCounts[13];
  groupCounts[4] = p->suffixCounts[14] + p->suffixCounts[15] + p->suffixCounts[16];
  groupCounts[5] = p->suffixCounts[0];

  for (i = 0; i < 6; i++) {
    groupOrder[i] = i;
  }
  for (i = 0; i < 5; i++) {
    for (j = 5; j > i; j--) {
      if (groupCounts[groupOrder[i]] < groupCounts[groupOrder[j]]) {
        u8 tmp = groupOrder[i];
        groupOrder[i] = groupOrder[j];
        groupOrder[j] = tmp;
      }
    }
  }

  // ストーリークリア時の後半を決める, 一番多い系統のこれまでに付いた中で一番上の段階にする
  // ただし S ランクの系統が一番多いときは前半を付けず最低でもヒーロー, そうでなければディスクやエルフの条件を先に見る
  if (groupOrder[0] == 0) {
    p->clearCodenamePrefix = CODENAME_NO_PREFIX;
    p->clearCodenameSuffix = HERO;
    for (i = 0; i < 8; i++) {
      if (p->suffixCounts[gCodeNameSuffixs[0][i]]) {
        p->clearCodenameSuffix = gCodeNameSuffixs[0][i];
      }
    }
  } else if (gScore.total->allDisksFound) {
    p->clearCodenamePrefix = CODENAME_DISK;
    p->clearCodenameSuffix = COLLECTOR;
  } else if ((s8)gScore.eachScore[5] < -30) {
    p->clearCodenamePrefix = CODENAME_ELF;
    p->clearCodenameSuffix = KILLER;
  } else if (p->allElvesBred) {
    p->clearCodenamePrefix = CODENAME_ELF;
    p->clearCodenameSuffix = BREEDER;
  } else if (p->allElvesCollected) {
    p->clearCodenamePrefix = CODENAME_ELF;
    p->clearCodenameSuffix = COLLECTOR;
  } else {
    p->clearCodenameSuffix = gCodeNameSuffixs[groupOrder[0]][0];
    for (i = 0; i < 8; i++) {
      if (p->suffixCounts[gCodeNameSuffixs[groupOrder[0]][i]]) {
        p->clearCodenameSuffix = gCodeNameSuffixs[groupOrder[0]][i];
      }
    }
  }
#else
  INCFUNC("asm/func/TotalScore_UpdateCodename.inc");
#endif
}
