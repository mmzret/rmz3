#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"

void FieldEvent_080f1fe4(GameState* g) {
  switch (g->mode[3]) {
    default: {
      FieldEvent_ManageSaveData(g);
      break;
    }

    case 0: {
      MsgWin_Continue(MSG_RBASE(1));  // シミュレーションのケッカが出るまでまだ時間がかかるみたい…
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
      s16 ans;
      if (IS_MSG_BUSY()) {
        return;
      }
      if ((ans = handleWrapTwoChoice(g)) != 0) {
        if (ans > 0) {
          g->mode[3] = 0x70;
          break;
        }
        if (ans == -1) {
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

    case 0x77: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_Continue(MSG_RBASE(3));  // データのカンリは、いつものようにわたしがするわね
      g->mode[3] = 3;
      break;
    }

    case 0x7C: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_Continue(MSG_RBASE(4));  // やすまなくてヘイキ？ 無理はしないでね
      g->mode[3] = 3;
      break;
    }
  }
}
