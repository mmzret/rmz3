#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "input.h"
#include "link.h"
#include "messages.h"
#include "msg_window.h"
#include "progress.h"
#include "sio/core.h"
#include "sio/mmbn4.h"
#include "system_data.h"

// コンピュータを調べたときの処理, 「しらべる」で進み具合に応じたメッセージを出し, 「通信する」でロックマンエグゼ4 と通信して受け取ったデータを保存する
// 0x080F21F4
void FieldEvent_Computer(GameState* p) {
  s16 ans;
  u8 result;

  switch (p->mode[3]) {
    case 0: {
      MsgWin_Continue(MSG_LINK_STARTED);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((MSG->mode == MSG_MODE_SELECT) && (gInput[0].pressed & B_BUTTON)) {
        MSG->flags |= MSG_FLAG_CANCEL;
      }
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(0x68);
      p->unk_008[1] = 0;
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 2: {
      if (IS_MSG_BUSY()) return;
      if ((ans = handleWrapTwoChoice(p)) == 0) return;
      if (ans > 0) {
        if (!FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
          MsgWin_Continue(MSG_NPC(140));  // ナニニツイテ シラベマスカ？   オメガについて   ドクター・バイルについて
        } else if (!FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
          MsgWin_Continue(MSG_NPC(141));  // ナニニツイテ シラベマスカ？   ダークエルフについて   ハルピュイアについて
        } else {
          MsgWin_Continue(MSG_NPC(142));  // ナニニツイテ シラベマスカ？   メナートについて   シエルについて
        }
        p->mode[3] = 1;
      } else if (ans == -1) {
        p->mode[3] = 5;
      } else {
        PlaySound(SE_NO);
        p->mode[3] = 3;
      }
      break;
    }
    case 3: {
      if (IS_MSG_BUSY()) return;
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 4: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        break;
      }
      gGameState.softResetEnabled = TRUE;
      SetGameMode(p, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
      break;
    }
    case 5: {
      if (IS_MSG_BUSY()) return;
      MsgWin_Continue(MSG_CHIP_TRADE_HELP);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 6: {
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(0x6A);
      p->unk_008[1] = 0;
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 7: {
      if (IS_MSG_BUSY()) return;
      if ((ans = handleWrapTwoChoice(p)) == 0) return;
      if (ans > 0) {
        p->mode[3]++;
      } else if (ans == -1) {
        p->mode[3] = 1;
      } else {
        PlaySound(SE_NO);
        gGameState.softResetEnabled = TRUE;
        p->mode[3] = 1;
      }
      break;
    }
    case 8: {
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(0x6B);
      gGameState.softResetEnabled = FALSE;
      Mmbn4_0800104c();
      p->mode[3]++;
      break;
    }
    case 9: {
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        DisableSerial();
        gGameState.softResetEnabled = TRUE;
        p->mode[3] = 1;
        break;
      }
      result = Mmbn4_08001134();
      if (result == 0) return;
      if (result == 2) {
        p->mode[3] = 12;
      } else if (result == 4) {
        p->mode[3] = 10;
      } else if (result == 0x10) {
        p->mode[3] = 10;
      }
      break;
    }
    case 10: {
      PlaySound(SE_NOT_ALLOWED);
      MsgWin_Continue(MSG_LINK_ERROR);
      DisableSerial();
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 11: {
      if (IS_MSG_BUSY()) return;
      p->mode[3] = 1;
      break;
    }
    case 12: {
      MsgWin_ShowChoice(0x6C);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 13: {
      result = Mmbn4_08001134();
      if (!Sio_IsSessionIdle()) {
        DisableSerial();
        p->mode[3] = 14;
      } else if (result == 4) {
        p->mode[3] = 10;
      } else if (result == 0x10) {
        p->mode[3] = 10;
      }
      break;
    }
    case 14: {
      Mmbn4_08001098();
      gUnkMmbn4 = gSystemSaveData.mmbn4;
      p->mode[3] = 15;
      break;
    }
    case 15: {
      result = Mmbn4_08001154();
      if (result == 0) return;
      if (result == 1) {
        if ((gSystemSaveData.mmbn4 == 0) && (SIO_LINK_WORK->unk_14.all == 0)) return;
        p->mode[3] = 16;
      } else if (result == 2) {
        p->mode[3] = 10;
      } else {
        p->mode[3] = 10;
      }
      break;
    }
    case 16: {
      result = Mmbn4_080011bc();
      if (result == 0) return;
      if (result == 1) {
        p->mode[3] = 17;
      } else if (result == 2) {
        p->mode[3] = 10;
      } else {
        p->mode[3] = 15;
      }
      break;
    }
    case 17: {
      result = Mmbn4_08001210();
      if (result == 0) return;
      if (result == 1) {
        p->mode[3] = 18;
      } else {
        p->mode[3] = 10;
      }
      break;
    }
    case 18: {
      result = Mmbn4_08001264();
      if (result == 0) return;
      if (result == 1) {
        p->frames = IS_MMBN4_DATA_SAVED();
        gSystemSaveData.mmbn4 = SIO_LINK_WORK->unk_14.half.lo | (SIO_LINK_WORK->unk_14.half.hi << 9);
        SystemData_Save();
        p->mode[3] = 19;
      } else {
        p->mode[3] = 10;
      }
      break;
    }
    case 19: {
      result = Mmbn4_08001298();
      if (result == 0) return;
      if (result == 1) {
        p->mode[3] = 20;
      } else {
        p->mode[3] = 20;
      }
      break;
    }
    case 20: {
      if (p->frames != IS_MMBN4_DATA_SAVED()) {
        MsgWin_Continue(MSG_LINK_DONE_CYBERSPACE_CHANGED);
      } else {
        MsgWin_Continue(MSG_LINK_DONE);
      }
      PlaySound(SE_NOTIFICATION);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 21: {
      if (IS_MSG_BUSY()) return;
      DisableSerial();
      p->mode[3] = 1;
      break;
    }
  }
}
