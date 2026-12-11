#ifndef __INCLUDE_VFX_TELOP_H__
#define __INCLUDE_VFX_TELOP_H__

#include "gba/gba.h"
#include "types.h"

// 画面の真ん中に BG0 で出すテロップ

// Entity.work[0], CreateTelop の kind
typedef enum {
  TELOP_MISSION_START = 0,      // "MISSION START", ステージとミニゲームの始まり
  TELOP_MISSION_FAILED = 1,     // "MISSION FAILED", ミッション中にやられて残機があるとき
  TELOP_MISSION_COMPLETED = 2,  // "MISSION COMPLETED", ステージクリア
  TELOP_WARNING = 3,            // "WARNING", ボス戦の前
  TELOP_GAME_OVER = 4           // "GAME OVER", 残機が 0 のときとミニゲームの終わり
} TelopKind;

/**
 * @param kind テロップの種類 (TelopKind)
 */
Entity* CreateTelop(u8 kind);

#endif  // __INCLUDE_VFX_TELOP_H__
