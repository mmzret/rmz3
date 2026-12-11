#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"

void FieldEvent_080f2f44(GameState* g) {
  s16 ans;

  switch (g->mode[3]) {
    default: {
      FieldEvent_ManageSaveData(g);
      break;
    }

    case 0: {
      MsgWin_Continue(MSG_RBASE(54));  // ええ、でも その前に…
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_ShowChoice(0x1302);  // 今までのことをキロクしておくわね… はい/いいえ
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 2: {
      if (IS_MSG_BUSY()) {
        return;
      }
      if ((ans = handleWrapTwoChoice(g)) != 0) {
        if (ans > 0) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_17);
          g->mode[3] = 0x70;
          break;
        }
        if (ans == -1) {
          SET_FLAG(gRunProgress.progress.flags, FLAG_17);
          g->mode[3] = 0x7C;
          break;
        }
        PlaySound(SE_NOT_ALLOWED);
      }
      break;
    }
    case 3: {
      if (IS_MSG_BUSY()) {
        return;
      }
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 12, 0));
      break;
    }

    case 0x77:
    case 0x7C: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_Continue(MSG_RBASE(55));  // ジョウホウが入手できそうなバショをピックアップしてみました
      g->mode[3] = 3;
      break;
    }
  }
}
