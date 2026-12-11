#include "process.h"

#include "boss.h"
#include "cyberelf.h"
#include "game.h"
#include "game/disk_analysis.h"
#include "game/menu.h"
#include "game/minigame.h"
#include "game/play.h"
#include "global.h"
#include "pickup.h"
#include "player.h"
#include "solid.h"
#include "weapon.h"
#include "widget.h"

COMMON_DATA ALIGNED(16) GameState gGameState = {};       // 0x02030B60
COMMON_DATA ALIGNED(16) CyberElf gElfEntities[16] = {};  // 0x02037020
COMMON_DATA ALIGNED(16) Player gPlayers[1] = {};         // 0x02037C60
COMMON_DATA ALIGNED(16) Pickup gPickups[10] = {};        // 0x02037EF0
COMMON_DATA ALIGNED(16) u8 _unused_020386a0[2352] = {};  // 0x020386A0, もともともう1種類Entityがあったのかも
COMMON_DATA ALIGNED(16) Weapon gWeapons[24] = {};        // 0x02038FD0
COMMON_DATA ALIGNED(16) Solid gSolids[22] = {};          // 0x0203A5F0
COMMON_DATA ALIGNED(16) Boss gBosses[5] = {};            // 0x0203B6D0
COMMON_DATA ALIGNED(16) Widget gWidgets[64] = {};        // 0x0203BB50

void Process_Game(Process* p) {
  static const GameLoopFunc sGameScenes[4] = {
      [SCENE_PLAY] = Scene_Play,
      [SCENE_MENU] = Scene_Menu,
      [SCENE_DEX] = Scene_DiskAnalysis,
      [SCENE_MINIGAME] = Scene_Minigame,
  };  // 0x083860A0

  FUN_08002428(p);
  while (TRUE) {
    sGameScenes[gGameState.mode[0]](&gGameState);
    SwitchProcess(TRUE);
  };
}

void SetGameMode(GameState* g, u32 mode) {
  *((u32*)g->mode) = mode;
  *((u32*)&g->frames) = 0;
  *(u32*)g->unk_008 = 0;
};
