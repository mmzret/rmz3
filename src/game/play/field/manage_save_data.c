#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"
#include "player.h"
#include "player/zero.h"
#include "process.h"
#include "progress.h"
#include "score.h"
#include "sram.h"
#include "stagerun.h"
#include "strings.h"
#include "system_data.h"
#include "text.h"

// gSaveScreenReadBuffer (src/game/play/play.c) と同じレイアウト, Play_SystemSaveScreen は一致しているのでこちらもこのレイアウトが正しいと思われる
static GameSaveData gSaveSlotReadBuffer;       // 0x020003A8, FieldEvent_ManageSaveData がセーブデータを読む先
static bool8 gSaveSlotExists[SECTOR_NUM];      // 0x020005F8, そのスロットにセーブデータがあるか
static u32 sSaveSlotPlayTime[SECTOR_NUM];      // 0x02000600, プレイ時間 (フレーム単位)
static u32 sSaveSlotRank[GAME_SECTOR_NUM];     // 0x02000618, ランク (enum ScoreRank)
static u8 sSaveSlotLap[GAME_SECTOR_NUM + 1];   // 0x0200062C, 周回数
static u8 sSaveSlotMode[GAME_SECTOR_NUM + 1];  // 0x02000634, 0: ノーマル, 1: ハード, 2: アルティメット

// セーブデータの記録, 呼び出し, 消去 (シエルの「セーブする」, 強制セーブ, タイトルの「つづきから」)
// 0x080F0658
// 残差は FLAG_RESUME_SAVED_STAGE が立っていないときの 4 分岐で, stageID に入れる 0x11 と StageRun_Load の第 1 引数が同じレジスタになる (目標は別々), Tier A-B は試済 (checkpoint 変数, 引数を g->save.stageID から渡す形)
NON_MATCH void FieldEvent_ManageSaveData(GameState* g) {
#ifdef NONMATCHING_C
  s16 i;  // 選択肢の答えとループのカウンタを兼ねる

  switch (g->mode[3]) {
    // 会話を閉じてフィールドに戻る
    case 0x3F: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        return;
      }
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
      return;
    }
    // 「キロクします / 呼び出します / 消します」を聞く
    case 0x40: {
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(2);
      g->unk_008[1] = 0;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 3 択の答え, B なら 0x3F
    case 0x41: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapThreeChoice(g)) != 0) {
        if (i == 1) {
          g->mode[3] = 0x42;
          return;
        }
        if (i == 2) {
          g->mode[3] = 0x49;
          return;
        }
        if (i == 3) {
          g->mode[3] = 0x52;
          return;
        }
        g->mode[3] = 0x3F;
      }
      return;
    }
    // 「どこにデータをキロクしますか？」
    case 0x42:
    case 0x70: {
      MsgWin_ShowChoice(3);
      g->mode[3]++;
      return;
    }
    // 「どのデータを呼び出しますか？」
    case 0x49:
    case 0x60: {
      MsgWin_ShowChoice(5);
      g->mode[3]++;
      return;
    }
    // 「どのデータを消しますか？」
    case 0x52: {
      MsgWin_ShowChoice(7);
      g->mode[3]++;
      return;
    }
    // 各スロットのセーブデータを読んで, 一覧に出す情報を集める
    case 0x43:
    case 0x4A:
    case 0x53:
    case 0x61:
    case 0x71: {
      for (i = 0; i < GAME_SECTOR_NUM; i++) {
        if (!Sram_ValidateSector(i, sizeof(GameSaveData))) {
          gSaveSlotExists[i] = FALSE;
        } else {
          TotalScore* score;
          gSaveSlotExists[i] = TRUE;
          Sram_StartRead(i, &gSaveSlotReadBuffer, sizeof(GameSaveData));
          do {
            do {
              Sram_Update();
            } while (gSramState.mode == 1);
          } while (gSramState.readResult == 0);
          score = &gSaveSlotReadBuffer.totalScore;
          sSaveSlotPlayTime[i] = score->playTime;
          sSaveSlotRank[i] = score->rank;
          sSaveSlotLap[i] = gSaveSlotReadBuffer.lap;
          sSaveSlotMode[i] = gSaveSlotReadBuffer.gameMode;
        }
      }
      g->mode[3]++;
      FALLTHROUGH;
    }
    // スロット一覧のカーソルとスクロールを初期化する
    case 0x44:
    case 0x4B:
    case 0x54:
    case 0x62:
    case 0x72: {
      g->frames = 0;
      g->unk_006 = 0;
      g->unk_008[0] = 0;
      g->unk_008[1] = 15;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // スロット一覧, 上下で選んで A で決定, B でやめる
    case 0x45:
    case 0x4C:
    case 0x55:
    case 0x63:
    case 0x73: {
      if (IS_MSG_BUSY()) return;
      if ((g->frames < GAME_SECTOR_NUM - 1) && (gInput[0].repeat & DPAD_DOWN)) {
        PlaySound(SE_CURSOR);
        g->frames++;
      }
      if ((g->frames > 0) && (gInput[0].repeat & DPAD_UP)) {
        PlaySound(SE_CURSOR);
        g->frames--;
      }
      if (g->frames < g->unk_006) g->unk_006 = g->frames;
      if (g->frames > g->unk_006 + 1) g->unk_006 = g->frames - 1;
      for (i = 0; i < GAME_SECTOR_NUM; i++) {
        s8 y = (i - g->unk_006) * 2;
        if (0 <= y && y <= 2) {
          if (!gSaveSlotExists[i]) {
            TextPrinter_Print(gStrNumber(i + 1), 9 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + y);
            TextPrinter_Print(STRING(STR_NO_DATA), 11 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + y);
          } else {
            PrintSaveDataRow(i, sSaveSlotRank[i], sSaveSlotPlayTime[i], sSaveSlotLap[i], sSaveSlotMode[i], y + 2);
          }
        }
      }
      TextPrinter_Print(STRING(STR_CURSOR), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + ((g->frames - g->unk_006) * 2));
      if (!(++g->unk_008[0] & 0x10)) {
        if (8 - IS_MSG_SHIFTED(MSG) * 7 > 3) {
          if (g->unk_006 != 0) {
            TextPrinter_PrintJIS(Unicode_CursorUp, 28 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2);
          }
          if (g->unk_006 != 3) {
            TextPrinter_PrintJIS(Unicode_CursorDown, 28 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 5);
          }
        } else {
          if (g->unk_006 != 0) {
            TextPrinter_PrintJIS(Unicode_CursorUp, 7 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2);
          }
          if (g->unk_006 != 3) {
            TextPrinter_PrintJIS(Unicode_CursorDown, 7 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 5);
          }
        }
      }
      if (g->unk_008[1] != 0) {
        g->unk_008[1]--;
        return;
      }
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        if (g->mode[3] == 0x63) {
          gStageRun.vm.transition = TRANSITION_OUT;
          g->mode[3] = 0x69;
          return;
        }
        if (g->mode[3] == 0x73) {
          g->mode[3] = 0x7C;
          return;
        }
        g->mode[3] = 0x40;
        return;
      }
      if (!(gInput[0].pressed & A_BUTTON)) return;
      if ((g->mode[3] == 0x45) || (g->mode[3] == 0x73)) {
        PlaySound(SE_YES);
        if (!gSaveSlotExists[g->frames]) {
          Progress_Store(&g->save.progress);
          StoreZeroStatus(g->z2, &g->save.status);
          Sram_StartWrite(g->frames, &gGameState.save, sizeof(GameSaveData));
          if (g->mode[3] == 0x45) {
            g->mode[3] = 0x48;
            return;
          }
          g->mode[3] = 0x76;
          return;
        }
      } else {
        if (!gSaveSlotExists[g->frames]) {
          PlaySound(SE_NOT_ALLOWED);
          return;
        }
        PlaySound(SE_YES);
      }
      g->mode[3]++;
      return;
    }
    // 「上がきしていいですか？」
    case 0x46:
    case 0x74: {
      MsgWin_ShowChoice(4);
      g->unk_008[1] = 1;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 上がきの答え, はいならセーブを始める
    case 0x47:
    case 0x75: {
      TextPrinter_Print(gStrNumber(g->frames + 1), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8);
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          Progress_Store(&g->save.progress);
          StoreZeroStatus(g->z2, &g->save.status);
          Sram_StartWrite(g->frames, &gGameState.save, sizeof(GameSaveData));
          g->mode[3]++;
          return;
        }
        g->mode[3] -= 5;
      }
      return;
    }
    // セーブが終わるのを待って「キロクしました」
    case 0x48:
    case 0x76: {
      if (gSramState.mode == 2) return;
      if (gSramState.writeResult == 0) return;
      MsgWin_Continue(MSG_DATA_SAVED);
      if (g->mode[3] == 0x48) {
        g->mode[3] = 0x40;
        return;
      }
      g->mode[3] = 0x77;
      return;
    }
    // 「呼び出していいですか？」
    case 0x4D:
    case 0x64: {
      MsgWin_ShowChoice(6);
      g->unk_008[1] = 0;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 呼び出しの答え, はいならロードを始める
    case 0x4E:
    case 0x65: {
      TextPrinter_Print(gStrNumber(g->frames + 1), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8);
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          Sram_StartRead(g->frames, &gGameState.save, sizeof(GameSaveData));
          g->mode[3]++;
          return;
        }
        g->mode[3] -= 5;
      }
      return;
    }
    // ロードが終わるのを待って「呼び出しました」
    case 0x4F:
    case 0x66: {
      TextPrinter_Print(gStrNumber(g->frames + 1), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8);
      if (gSramState.mode == 1) return;
      if (gSramState.readResult == 0) return;
      MsgWin_Continue(MSG_DATA_LOADED);
      g->mode[3]++;
      FALLTHROUGH;
    }
    // ロードしたデータを反映して暗転する
    case 0x50:
    case 0x67: {
      if (IS_MSG_BUSY()) return;
      MissionScore_Reset(g->save.stageID, &g->save.totalScore);
      LoadZeroStatus(g->z2, &g->save.status);
      Progress_Load(g->save.stageID, &g->save.progress);
      gStageRun.vm.transition = TRANSITION_OUT;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 暗転が終わったら, 進み具合に応じたステージから始める
    case 0x51:
    case 0x68: {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm & 0xFFFF);
        gStageRun.vm.bgm = MUS_NONE;
      }
      MSG->flags |= MSG_FLAG_TERMINATE;
      if (gStageRun.vm.transition != 0) return;
      if ((gScore.total)->clearCount == 0) {
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_RESUME_SAVED_STAGE);
        CLEAR_FLAG(g->save.progress.flags, FLAG_RESUME_SAVED_STAGE);
        if (FLAG(gRunProgress.progress.flags, FLAG_HARD)) (&(g->save))->gameMode = GAMEMODE_HARD;
        if (FLAG(gRunProgress.progress.flags, FLAG_ULTIMATE)) (&(g->save))->gameMode = GAMEMODE_ULTIMATE;
        g->save.stageID = ST_SPACECRAFT;
        StageRun_Init(ST_SPACECRAFT);
      } else if (FLAG(gRunProgress.progress.flags, FLAG_RESUME_SAVED_STAGE)) {
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_RESUME_SAVED_STAGE);
        CLEAR_FLAG(g->save.progress.flags, FLAG_RESUME_SAVED_STAGE);
        StageRun_Init(g->save.stageID);
      } else if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE)) {
        g->save.stageID = ST_BASE;
        StageRun_Load(ST_BASE, 10);
      } else if (FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_13)) {
        g->save.stageID = ST_BASE;
        StageRun_Load(ST_BASE, 14);
      } else if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_BRAIN_CONTROL)) {
        g->save.stageID = ST_BASE;
        StageRun_Load(ST_BASE, 17);
      } else {
        g->save.stageID = ST_BASE;
        StageRun_Load(ST_BASE, 2);
      }
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      return;
    }
    // 「消していいですか？」
    case 0x56: {
      MsgWin_ShowChoice(8);
      g->unk_008[1] = 1;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 消去の答え, はいならスロットを消す
    case 0x57: {
      TextPrinter_Print(gStrNumber(g->frames + 1), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8);
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          Sram_DeleteSector(g->frames);
          MsgWin_Continue(MSG_DATA_DELETED);
          g->mode[3] = 0x40;
          return;
        }
        g->mode[3] = 0x52;
      }
      return;
    }
    // 「つづきから」の一覧で B を押したとき, 暗転が終わったらソフトリセットする
    case 0x69: {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm & 0xFFFF);
        gStageRun.vm.bgm = MUS_NONE;
      }
      MSG->flags |= MSG_FLAG_TERMINATE;
      if (gStageRun.vm.transition == 0) ExitProcess();
      return;
    }
  }
#else
  INCFUNC("asm/func/FieldEvent_ManageSaveData.inc");
#endif
}
