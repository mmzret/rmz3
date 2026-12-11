#ifndef __INCLUDE_PROGRESS_H__
#define __INCLUDE_PROGRESS_H__

#include "gba/gba.h"
#include "types.h"

// Progress.vars の添字, ROM のデータもこの通し番号で添字を持つ
enum ProgressVar {
  PVAR_CHAT = 0,                // 0..28: 会話の進行度
  PVAR_KILL_COUNT = 29,         // 29..69: 雑魚敵の種類ごとの撃破数 (ENEMY_KILLCOUNT)
  PVAR_VOLCANO_CONTAINER = 70,  // 70..71: 火山のリコイルで動かす棺桶みたいなコンテナの移動量(ピクセル単位), VolcanoContainer_Init
  PVAR_COUNT = 72,
};

#define ENEMY_KILLCOUNT(n) (gRunProgress.progress.vars[PVAR_KILL_COUNT + n])
#define IS_MISSION (!FLAG(gRunProgress.progress.flags, IS_FREERUN))
#define IS_METTAUR (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED))

// --------------------------------------------

// ゲームの進行状況, フラグと変数の集まりで, セーブスロットごとに保存される (GameSaveData.progress)
// eFacilityLitAreas と _[3] は元は vars[72..75] (u8 vars[76] で 84 バイト) だった可能性がある, コードからは区別できない
typedef struct Progress {
  u8 flags[8];           // 0x00, ビット番号は "include/constants/flag.h"
  u8 vars[PVAR_COUNT];   // 0x08, 通し番号の変数, 添字は enum ProgressVar
  u8 eFacilityLitAreas;  // 0x50, エネルギー施設で照明が点いているエリアのbitfield, bit n がエリア n (0..5 は LightSwitch が点ける)
} Progress;              // 84 bytes
static_assert(sizeof(Progress) == 84);

// ステージ 1 回分の進行状況の作業用の写し, ラン開始時に Progress_Load で GameSaveData.progress から読み込み, ラン終了時に Progress_Store で書き戻す
typedef struct RunProgress {
  u16 stageID;        // 0x00, Progress_Load がラン開始時のステージ ID を入れる
  u16 _;              // 0x02, padding
  Progress progress;  // 0x04
} RunProgress;        // 88 bytes
static_assert(sizeof(RunProgress) == 88);

// --------------------------------------------

extern RunProgress gRunProgress;  // 0x0202FDC0

// --------------------------------------------

void Progress_Load(u8 stageID, Progress* src);
void Progress_Store(Progress* dst);
void Progress_Init(Progress* p);

#endif  // __INCLUDE_PROGRESS_H__
