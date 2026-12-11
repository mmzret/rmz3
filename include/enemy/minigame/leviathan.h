#ifndef __INCLUDE_ENEMY_MINIGAME_LEVIATHAN_H__
#define __INCLUDE_ENEMY_MINIGAME_LEVIATHAN_H__

#include "entity.h"
#include "game/minigame.h"
#include "gba/gba.h"

// レヴィアタンのミニゲーム (さかなツクツク) に出てくるものの種類, LeviathanMinigameEnemy の work[0]
enum LeviathanMinigameEnemyKind {
  LVMG_SHARKSEAL,    // メカニロイド, 倒すと 1 秒増える
  LVMG_SHELLUNO,     // コンボを続けると出るメカ貝, 倒すと 5 秒増える
  LVMG_SEA_BREAM,    // 生き物, 突くと 5 秒減る
  LVMG_ANGEL_FISH,   // 生き物
  LVMG_CRAB,         // 生き物, 海底を歩く
  LVMG_FISH_SCHOOL,  // 生き物
  LVMG_TIME_POPUP,   // 増えた秒数とコンボ数, もしくは MISS を出す文字
};

void CreateLeviathanMinigameEnemy(LeviathanMinigameState* s, s32 y, u8 side, u8 kind);
Entity* CreateLeviathanMinigameCrab(LeviathanMinigameState* s, u8 side);

#endif  // __INCLUDE_ENEMY_MINIGAME_LEVIATHAN_H__
