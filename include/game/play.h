#ifndef __INCLUDE_GAME_PLAY_H__
#define __INCLUDE_GAME_PLAY_H__

#include "game.h"
#include "gba/gba.h"
#include "sram.h"
#include "types.h"

// SCENE_PLAY, gGameState.mode[1]
enum {
  PLAY_STATE_NEW_GAME = 0,
  PLAY_STATE_CONTINUE = 1,
  PLAY_STATE_NOP_2 = 2,
  PLAY_STATE_ENTER_FIELD = 3,
  PLAY_STATE_FIELD = 4,
  PLAY_STATE_OPEN_MENU = 5,
  PLAY_STATE_CLOSE_MENU = 6,
  PLAY_STATE_SWITCH_CYBERSPACE = 7,
  PLAY_STATE_END_RUN = 8,
  PLAY_STATE_GAME_OVER = 9,
  PLAY_STATE_NOP_10 = 10,
  PLAY_STATE_UNLOCK_MINIGAME = 11,
  PLAY_STATE_SYSTEM_SAVE_SCREEN = 12,
  PLAY_STATE_START_SPECIAL_MODE = 13,
  PLAY_STATE_START_DEMO_PLAY = 14,
  PLAY_STATE_SKIP_EVENT = 15,
};

void Play_PrintSaveDataRow(u8 idx, u8 rank, u32 playTime, u8 lap, u8 mode, u8 y8);
void EnableCyberSpaceColorFilter(void);
void DisableCyberSpaceColorFilter(void);
void Scene_Play(GameState* g);
void SaveGraphicState(GameState* g);
void RestoreGraphicState(GameState* g);

#endif  // __INCLUDE_GAME_PLAY_H__
