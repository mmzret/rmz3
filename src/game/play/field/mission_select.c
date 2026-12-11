#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"

void FieldEvent_MissionSelect(GameState* g) {
  s16 ans;

  switch (g->mode[3]) {
    default: {
      FieldEvent_CmdRoomTalk(g);
      break;
    }

    case 0: {
      MsgWin_Continue(MSG_RBASE(13));  // またせちゃったわね ゼロ… ジュンビはいい？
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_ShowChoice(0x130E);
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 2: {
      if (IS_MSG_BUSY()) {
        return;
      }
      if ((ans = handleWrapTwoChoice(g)) != 0) {
        if (ans > 0) {
          g->mode[3] = 18;
        } else {
          g->mode[3] = 11;
        }
      }
      break;
    }

    case 3: {
      if (IS_MSG_BUSY()) {
        return;
      }
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 4: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
      } else {
        SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
      }
      break;
    }

    case 11: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_Continue(MSG_RBASE(15));  // では、ジュンビができましたら いつでも声をおかけください…
      g->mode[3] = 3;
      break;
    }
  }
}
