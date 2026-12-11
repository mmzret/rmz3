#ifndef __INCLUDE_PLAYER_MINIGAME_H__
#define __INCLUDE_PLAYER_MINIGAME_H__

// ミニゲームの操作キャラ (src/player/minigame/)

#include "types.h"

union MinigameState;

Entity* CreatePlayerCopyX(union MinigameState* q, Coords32* c, u8 n);
void CreatePlayerFefnir(union MinigameState* q, s32 x, s32 y);
Entity* CreatePlayerHarpuia(void* q, Coords32* c, u8 n);
Entity* CreatePlayerLeviathan(void* q, s32 x, s32 y);
Entity* CreatePlayerPhantom(void* q, s32 x, s32 y);
Entity* CreateZeroMini(void* q, Coords32* c, u8 n);

#endif  // __INCLUDE_PLAYER_MINIGAME_H__
