#include "progress.h"

#include "game.h"
#include "global.h"

RunProgress gRunProgress;

/**
 * @brief src を作業用の gRunProgress に読み込み, ラン 1 回の間だけ有効なフラグと撃破数を下ろす
 * @param src 読み込む進行状況, gGameState.save.progress か gGameState.save.savedProgress (ゲームオーバー時のみ)
 * @note 0x080195F4
 */
void Progress_Load(u8 stageID, Progress* src) {
  s16 i;
  gRunProgress.stageID = stageID;
  MemCopy32(src, &gRunProgress.progress, sizeof(Progress));
  CLEAR_FLAG(gRunProgress.progress.flags, IN_CYBERSPACE);
  CLEAR_FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED);
  CLEAR_FLAG(gRunProgress.progress.flags, GIANT_ELF_ENABLED);
  CLEAR_FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED);
  CLEAR_FLAG(gRunProgress.progress.flags, ELF_B4_ENABLED);
  CLEAR_FLAG(gRunProgress.progress.flags, DYLPHINA_ENABLED);
  CLEAR_FLAG(gRunProgress.progress.flags, METTAUR_ENABLED);
  CLEAR_FLAG(gRunProgress.progress.flags, FLAG_GIANT_ELEVATOR_WALL_BROKEN);
  for (i = PVAR_KILL_COUNT; i < PVAR_VOLCANO_CONTAINER; i++) {
    ENEMY_KILLCOUNT(i - PVAR_KILL_COUNT) = 0;
  }
  gRunProgress.progress.eFacilityLitAreas = 0;
}

/**
 * @brief p を新しいゲームの進行状況に初期化する (gRunProgress とは無関係)
 * @param p 初期化する進行状況 (常に &gGameState.save.progress っぽい)
 * @note 0x08019678
 */
void Progress_Init(Progress* p) {
  MemFill32(0, p, sizeof(Progress));
  SET_FLAG(p->flags, FLAG_BUSTER_ONLY);
  SET_FLAG(p->flags, FLAG_SABER_ONLY);
}

/**
 * @brief 作業用の gRunProgress の内容を dst に書き戻す
 * @note 0x080196B8
 */
void Progress_Store(Progress* dst) { MemCopy32(&gRunProgress.progress, dst, sizeof(Progress)); }
