#ifndef __INCLUDE_SCORE_H__
#define __INCLUDE_SCORE_H__

#include "constants/constants.h"
#include "gba/gba.h"

typedef enum {
  RANK_F = 0,
  RANK_E = 1,
  RANK_D = 2,
  RANK_C = 3,
  RANK_B = 4,
  RANK_A = 5,
  RANK_S = 6,
} ScoreRank;  // Rank, ResultState.rank, TotalScore.rank

// ゲーム全体を通じた、プレイヤーの戦績 (= プレイヤーの上手さによって変わるものを管理する)
typedef struct TotalScore {
  u8 extraLife;               // 0x00
  u8 rank;                    // 0x01, see ScoreRank
  u8 codenameSuffix;          // 0x02
  u8 prevCodenameSuffix;      // 0x03, 称号を決め直す前の codenameSuffix
  u8 codenamePrefix;          // 0x04
  u8 pad_05;                  // 0x05
  bool8 allElvesCollected;    // 0x06, エルフを全種類捕まえているか(育てているかは無関係)
  u8 allElvesBred : 4;        // 0x07.0, 0 or 1, 1 なら 全部のエルフを育てきってる(称号エルフブリーダーの条件を満たしているか)
  u8 allDisksFound : 4;       // 0x07.4, 0 or 1, 1 なら 全てのシークレットディスクを取得している(解析の有無は問わない)
  u8 clearCodenameSuffix;     // 0x08, ストーリークリア時に適用される
  u8 clearCodenamePrefix;     // 0x09, ストーリークリア時に適用される
  s16 scoreSum;               // 0x0A, 今までクリアしたステージのスコアの合計
  u32 playTime;               // 0x0C, フレーム単位のプレイ時間
  u8 clearCount;              // 0x10, 今までクリアしたステージの数
  u8 unusedClearCount;        // 0x11, clearCountと全く同じ内容
  u8 unk_12;                  // 0x12
  u8 lastStage;               // 0x13, 最後にクリアしたステージ
  u32 clearedMissions;        // 0x14, クリア済みミッション を表すbitfield
  u32 unusedClearedMissions;  // 0x18, clearedMissions と全く同じ内容
  u32 unk_1c;                 // 0x1C
  u8 suffixCounts[20];        // 0x20, 称号の後半ごとの, これまでに付いた回数
  u8 suffixIdx[8];            // 0x34, 系統 (gCodeNameSuffixs の行) ごとの後半の段階 (列, 0..7), その系統で終えたミッションが続くと上がり, 他の系統になると 0 に戻る
  u8 prefixCounts[16];        // 0x3C, 称号の前半ごとの, これまでに付いた回数
  u8 fusionCount;             // 0x4C, フュージョンエルフを使った回数 リザルトのエルフ使用回数に反映されるが、減点には反映せず
} TotalScore;
static_assert(sizeof(TotalScore) == 80);

// 現在進行中のミッションの戦績
typedef struct MissionScore {
  TotalScore* total;              // 0x00
  u8 stageID;                     // 0x04, ミッション開始時に、 MissionScore_Reset でミッションのステージIDがセットされる
  s8 resultScore;                 // 0x05, CalcMissionScore でセットされる
  u8 unk_06;                      // 0x06
  s8 missionPoint;                // 0x07, 0~20, ミッション中は、これらの値(retryCount まで)をリアルタイムに更新して、最後に CalcMissionScore でスコアを計算して、 resultScore, eachScore にセットする
  u32 clearTime;                  // 0x08, Frame
  u16 enemyCount;                 // 0x0C
  u16 totalDamage;                // 0x0E
  u32 elfPenalty;                 // 0x10, エルフの使った数じゃなくて、エルフ使用による永続的な減点
  u16 retryCount;                 // 0x14
  u8 eachScore[6];                // 0x16, ミッション中は変化しない (CalcMissionScore で計算してセットされる), 0: mission, 1: clear time, 2: enemy count, 3: total damage, 4: retry count, 5: elf
  u16 weaponCount[WEAPON_KINDS];  // 0x1C, Weapon use count, 武器を使うとリアルタイムに更新される
} MissionScore;
static_assert(sizeof(MissionScore) == 36);

extern MissionScore gScore;  // 0x0202FE20

void TotalScore_Clear(TotalScore* p);
void MissionScore_Reset(u8 stageID, TotalScore* total_score);
void MissionScore_AddDamage(u16 damage);

#define gClearedMissions ((gScore.total)->clearedMissions)

static inline void IncWeaponUseCount(MissionScore* score, s32 idx) {
  if (score->weaponCount[idx] < 0xFFFF) score->weaponCount[idx]++;
}

#endif  // __INCLUDE_SCORE_H__
