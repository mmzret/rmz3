#include "game/play/field.h"

#include "game.h"
#include "global.h"
#include "hud.h"
#include "msg_window.h"
#include "player.h"
#include "score.h"
#include "stagerun.h"
#include "vm.h"

static void FieldEvent_Nop(GameState* _);

// 00 04 xx nn
const GameLoopFunc gFieldEvents[14] = {
    FieldEvent_Nop,
    FieldEvent_ManageSaveData,
    FieldEvent_CmdRoomTalk,
    FieldEvent_CerveauTalk,
    FieldEvent_080f1fe4,
    FieldEvent_MissionSelect,
    FieldEvent_Computer,
    FieldEvent_SunkenLibrarySearch,
    FieldEvent_080f2c24,
    FieldEvent_AfterMissileTalk,
    FieldEvent_080f2e44,
    FieldEvent_080f2f44,
    FieldEvent_080f3044,
    FieldEvent_Save_080f3128,
};

void CheckItemGain(GameState* p) {
  if ((gECrystalGainAmount != 0) && ((--gECrystalGainAmount & 3) == 3)) {
    bool8 ok = Player_AddECrystal(p->z2, 4);
    if (ok) {
      PlaySound(SE_GAIN_ECRYSTAL);
    } else {
      gECrystalGainAmount = 0;
    }
  }

  if (!(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    if ((gLifeRecoverAmount != 0) && ((p->z2->body).hp) >= Player_GetMaxHP(p->z2)) {
      gSubtankRecoverAmount += gLifeRecoverAmount;
      gLifeRecoverAmount = 0;
    }
    if ((gSubtankRecoverAmount != 0) && ((--gSubtankRecoverAmount & 3) == 3)) {
      if (!Player_FillSubtank(p->z2)) gSubtankRecoverAmount = 0;
    }
    if ((gLifeRecoverAmount != 0) && ((--gLifeRecoverAmount & 3) == 3)) {
      if (!Player_UseSubtank(p->z2)) gLifeRecoverAmount = 0;
    }
  } else {
    gLifeRecoverAmount = 0;
  }
}

void DrawHUD(GameState* _) {
  s8 ok = FALSE;
  if ((!(gStageRun.vm.active & VM_ACTIVE)) && (gStageRun.vm.indicator == NULL) && (gGameState.mode[2] == 0) && (gMsgWin.message.state.u8[0] != MSG_STYLE_MUGSHOT) && (gHUD.z != NULL)) {
    HUD_Draw();
    ok = TRUE;
  }
  if (!ok) {
    gHUD.offset_y = 0;
  }
  HUD_DrawTimeLeft();
}

void RunFieldEvent(GameState* p) {
  (gFieldEvents[p->mode[2]])(p);
  return;
}

static void FieldEvent_Nop(GameState* _) { return; }
