#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"

void FieldEvent_080f2e44(GameState* g) {
  s16 ans;
  switch (g->mode[3]) {
    default: {
      FieldEvent_CmdRoomTalk(g);
      break;
    }

    case 0: {
      MsgWin_Continue(MSG_RBASE(50));  // ゼロ……わたし…… 略 ネオ・アルカディアのしんこうルートをモニターにヒョウジします, 0x08384949
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      if (IS_MSG_BUSY()) {
        return;
      }
      MsgWin_ShowChoice(0x130E);  // ミッションをセンタクしますか？ はい/いいえ
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 2: {
      if (IS_MSG_BUSY()) {
        return;
      }
      if ((ans = handleWrapTwoChoice(g)) != 0) {
        if (ans > 0) {
          g->mode[3] = 0x12;
        } else {
          g->mode[3] = 0x0B;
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
        break;
      }
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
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
