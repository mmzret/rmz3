#include "camera.h"
#include "entity.h"
#include "game.h"
#include "game/disk_analysis.h"
#include "game/play.h"
#include "game/play/field.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"
#include "progress.h"
#include "quake.h"
#include "stagerun.h"
#include "text.h"
#include "vm.h"
#include "world.h"

void FieldEvent_CerveauTalk(GameState* g) {
  switch (g->mode[3]) {
    default: {
      if (IS_MSG_BUSY()) {
        return;
      }
      if (MSG->nextLabel == 0x09) {  // ディスク092(エチューン)
        if (IS_MSG_OPEN()) {
          MSG->flags |= MSG_FLAG_TERMINATE;
          break;
        }
        gTextPrinter.insertedText = (char*)STRING(STR_DISK_NO(DISK_ELF_ACHOON));  // "092"
        MsgWin_Show(MSG_GOT_DISK, 0x5A);
        SecretDisk_GetInStageRun(DISK_ID(DISK_ELF_ACHOON));
        break;
      }

      g->mode[3] = 0x0;
      FALLTHROUGH;
    }
    case 0: {
      MsgWin_ShowChoice(0x66);  // なんのようかな？ シークレットディスクのカイセキ or 話をする
      g->unk_008[1] = 0;
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      s16 ans;
      if (IS_MSG_BUSY()) {
        return;
      }
      if ((ans = handleWrapTwoChoice(g)) != 0) {
        if (ans > 0) {
          g->mode[3] = 3;
          break;
        }
        if (ans == -1) {
          if (!FLAG(gRunProgress.progress.flags, FLAG_10)) {
            MsgWin_Continue(MSG_NPC(7));  // おや？ シエルのところへ行かなくていいのかい？ ...
          } else {
            if (!FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
              if (gRunProgress.progress.vars[1] == 0) {
                MsgWin_Continue(MSG_NPC(8));  // おお、ゼロか…
                if (IS_DISK_UNLOCKED(gStageDiskManager.disk, 91)) {
                  gRunProgress.progress.vars[1] = 2;
                } else {
                  gRunProgress.progress.vars[1] = 1;
                }
              } else {
                if (gRunProgress.progress.vars[1] == 1) {
                  MsgWin_Continue(MSG_NPC(9));  // キミのブキを作るのに ムチュウになりすぎて
                  gRunProgress.progress.vars[1] = 2;
                } else {
                  MsgWin_Continue(MSG_NPC(14));  // ディスクは、いろんな人から もらえると思うから まめに会いに行ったほうがいいぞ！
                }
              }
            } else {
              if (!FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
                if (gRunProgress.progress.vars[1] < 3) {
                  MsgWin_Continue(MSG_NPC(10));  // ドクター・バイル…
                  gRunProgress.progress.vars[1] = 3;
                } else {
                  MsgWin_Continue(MSG_NPC(11));  // ハルピュイアのことだが…
                }
              } else {
                if (gRunProgress.progress.vars[1] < 4) {
                  MsgWin_Continue(MSG_NPC(12));  // おお、ゼロか.. ドクターバイルはとてもおそろしいヤツだ ...
                  gRunProgress.progress.vars[1] = 4;
                } else {
                  MsgWin_Continue(MSG_NPC(13));  // ゼロ.. ここからさきの戦いは ...
                }
              }
            }
          }
          g->mode[3] = 0xFF;
          break;
        }
        PlaySound(SE_NO);
        g->mode[3] = 2;
      }
      break;
    }
    case 2: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
      } else {
        SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
      }
      break;
    }
    case 3: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        break;
      }
      gStageRun.vm.transition = TRANSITION_OUT;
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 4: {
      if (gStageRun.vm.transition == 0) {
        SaveGraphicState(g);
        SetGameMode(g, GAMEMODE(SCENE_DEX, 0, 0, 0));
      }
      break;
    }
    case 5: {
      RestoreGraphicState(g);
      gStageRun.vm.transition = TRANSITION_IN;
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 6: {
      if (gStageRun.vm.transition == 0) {
        g->mode[3] = 0xFF;
      }
      break;
    }
  }
}
