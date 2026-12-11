#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"
#include "player.h"
#include "player/zero.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "strings.h"
#include "text.h"
#include "vfx.h"
#include "vm.h"

#define FREE_STAGE_COUNT 15  // フリーランできるステージの数

VFX* CreateMissionSelect(s16* cursor);
void CloseMissionSelect(VFX* p);

static const u8 sMissionStageIDs[MISSION_COUNT];
static const StringID sMissionDescStrings[MISSION_COUNT];
static const MsgID MissionSummaryMsgIDs[MISSION_COUNT];
static const MsgID MissionAskMsgIDs[MISSION_COUNT];
static const u8 sFreeRunStageIDs[FREE_STAGE_COUNT];
static const StringID sFreeRunStageNames[FREE_STAGE_COUNT];
static const MsgID FreeRunStageConfirmMsgIDs[FREE_STAGE_COUNT];

// 司令室でオペレーターとシエルに話しかけたときの処理, ミッション選択, フリーランのステージ選択, セーブ
// 0x080F10B8
void FieldEvent_CmdRoomTalk(GameState* g) {
  s16 i;     // 選択肢の答えとループのカウンタを兼ねる (分けると目標とレジスタが変わる)
  s16 left;  // まだクリアしていないミッションの数

  switch (g->mode[3]) {
    // 0x40 など: セーブデータの管理 (シエルの「セーブする」)
    default: {
      FieldEvent_ManageSaveData(g);
      return;
    }
    // 司令室に入ったとき, まだセルヴォからロッドとシールドを受け取っていない (シミュレーションの結果待ち) なら, オペレーターとシエルのどちらに話しかけるかを聞く
    case 0: {
      if (!FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD)) {
        g->mode[3] = 3;
        return;
      }
      MsgWin_ShowChoice(MSG_CMD_PROMPT);
      g->unk_008[1] = 0;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // だれに話しかけるかの答え, オペレーターなら 5, シエルなら 3, やめるなら 2
    case 1: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          MsgWin_ShowChoice(0xF);
          g->mode[3] = 5;
          return;
        }
        if (i == -1) {
          g->mode[3] = 3;
          return;
        }
        PlaySound(SE_NO);
        g->mode[3] = 2;
      }
      return;
    }
    // 会話を閉じてフィールドに戻る
    case 2: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        return;
      }
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
      return;
    }
    // シエル: 「なにかしら?」と聞く
    case 3:
    case 0x3F: {
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(MSG_CMD_CIEL_PROMPT);
      g->unk_008[1] = 0;
      g->mode[3] = 4;
      FALLTHROUGH;
    }
    // シエルへの答え, セーブなら 0x40, 話すなら進み具合に応じた会話 (洗脳イベント中ならアンダー・アルカディアへの出発スクリプト)
    case 4: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          g->mode[3] = 0x40;
          return;
        }
        if (i != -1) {
          g->mode[3] = 2;
          return;
        }
        if (FLAG(gRunProgress.progress.flags, FLAG_BRAIN_CONTROL) && !FLAG(gRunProgress.progress.flags, FLAG_SUBARCADIA_DONE)) {
          VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][19]);
          StageRun_SetCheckpoint(0x13);
          MSG->flags |= MSG_FLAG_TERMINATE;
          g->mode[3] = 0x19;
          return;
        }
        if (!FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD)) {
          MsgWin_Continue(MSG_RBASE(5));  // セルヴォには、もう会ったの？
        } else if (!FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
          if (gRunProgress.progress.vars[0] == 0) {
            MsgWin_Continue(MSG_NPC(0));  // ゼロ… さっきはとりみだしちゃって ごめんなさい…
            gRunProgress.progress.vars[0] = 1;
          } else {
            MsgWin_Continue(MSG_NPC(1));  // ゼロ…
          }
        } else if (!FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
          if (gRunProgress.progress.vars[0] < 2) {
            MsgWin_Continue(MSG_NPC(2));  // ゼロ……
            gRunProgress.progress.vars[0] = 2;
          } else {
            MsgWin_Continue(MSG_NPC(3));  // ゼロ…
          }
        } else if (gRunProgress.progress.vars[0] < 3) {
          MsgWin_Continue(MSG_NPC(4));  // ゼロ…
          gRunProgress.progress.vars[0] = 3;
        } else if (gRunProgress.progress.vars[0] < 4) {
          MsgWin_Continue(MSG_NPC(5));  // ゼロ…
          gRunProgress.progress.vars[0] = 4;
        } else {
          MsgWin_Continue(MSG_NPC(6));  // ゼロ…
        }
        g->mode[3] = 3;
      }
      return;
    }
    // オペレーターへの答え, ミッションを選ぶなら選べる範囲を決めて 6, フリーランなら 0xD
    case 5: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          if (FLAG(gRunProgress.progress.flags, FLAG_SUBARCADIA_DONE)) {
            g->mode[3] = 0x13;
            return;
          }
          if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_BRAIN_CONTROL)) {
            MsgWin_Continue(MSG_RBASE(68));  // データのカイセキ中です しばらく おまちください
            g->mode[3] = 0x18;
            return;
          }
          if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) && FLAG(gRunProgress.progress.flags, FLAG_BRAIN_CONTROL)) {
            MsgWin_Continue(MSG_RBASE(69));  // ジョウホウのカイセキ… カンリョウしました
            g->mode[3] = 0x18;
            return;
          }
          // 選べるミッションの範囲 (sMissionStageIDs の添字) を進み具合から決める
          {
            s32 first, last;
            u8 x, x4;
            MsgWin_Continue(MSG_SHOW_SELECTABLE_MISSIONS);
            first = FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) ? 4 : 0;
            x = FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE);
            g->frames = g->unk_006 = FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE) ? first + (x + 3) : first + x;
            last = FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) ? 6 : 3;
            x4 = FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE) * 4;
            g->unk_008[0] = FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE) ? last + (x4 + 1) : last + x4;
            *(VFX**)g->scene.raw = NULL;
          }
          g->mode[3]++;
          return;
        }
        if (i == -1) {
          g->mode[3] = 0xD;
          return;
        }
        g->mode[3] = 2;
      }
      return;
    }
    // ミッション選択画面を出す (ボスの顔アイコンを作る)
    case 6: {
      if (IS_MSG_BUSY()) return;
      if (*(VFX**)g->scene.raw == NULL) *(VFX**)g->scene.raw = CreateMissionSelect(&g->frames);
      MsgWin_ShowChoice(0x13);
      g->unk_008[1] = 60;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // ミッション選択, 左右で選んで A で決定, B でやめる
    case 7: {
      if (g->unk_008[1] != 0) g->unk_008[1]--;
      if (g->unk_006 != g->unk_008[0]) {
        if (gInput[0].repeat & DPAD_RIGHT) {
          if (++g->frames > g->unk_008[0]) g->frames = g->unk_006;
          PlaySound(SE_CURSOR);
        }
        if (gInput[0].repeat & DPAD_LEFT) {
          if (g->frames == g->unk_006) {
            g->frames = g->unk_008[0];
          } else {
            g->frames--;
          }
          PlaySound(SE_CURSOR);
        }
      }
      if (IS_MSG_BUSY()) return;
      if (!(gClearedMissions & (1 << sMissionStageIDs[g->frames]))) {
        TextPrinter_Print(STRING(sMissionDescStrings[g->frames]), 2, 13);
      } else {
        TextPrinter_Print(STRING(STR_MISSION_ALREADY_DONE), 2, 13);
      }
      if (g->unk_008[1] != 0) return;
      if (gInput[0].pressed & A_BUTTON) {
        if (gClearedMissions & (1 << sMissionStageIDs[g->frames])) {
          PlaySound(SE_NOT_ALLOWED);
          return;
        }
        PlaySound(SE_YES);
        MsgWin_Continue(MissionSummaryMsgIDs[g->frames]);
        g->mode[3]++;
        return;
      }
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        CloseMissionSelect(*(VFX**)g->scene.raw);
        g->mode[3] = 0xB;
      }
      return;
    }
    // 選んだミッションの説明のあと「このミッションでいいですか?」と聞く
    case 8: {
      if (IS_MSG_BUSY()) return;
      g->unk_008[1] = 0;
      MsgWin_ShowChoice(MissionAskMsgIDs[g->frames]);
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 確認の答え, はいなら出発のスクリプト, いいえなら残りのミッションが 2 つ以上あるときだけ選び直す
    case 9: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          CloseMissionSelect(*(VFX**)g->scene.raw);
          VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][6]);
          MSG->flags |= MSG_FLAG_TERMINATE;
          g->mode[3] = 0xC;
          return;
        }
        left = 1;
        if (!FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
          left = !(gClearedMissions & (1 << ST_VOLCANO)) + !(gClearedMissions & (1 << ST_OCEAN)) + !(gClearedMissions & (1 << ST_REPAIR_FACTORY)) + !(gClearedMissions & (1 << ST_OLD_RESIDENTIAL));
        } else if (!FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE)) {
          left = !(gClearedMissions & (1 << ST_TWILIGHT_DESERT)) + !(gClearedMissions & (1 << ST_ANATRE_FOREST)) + !(gClearedMissions & (1 << ST_ICE_BASE));
        } else if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
          left = !(gClearedMissions & (1 << ST_E_FACILITY)) + !(gClearedMissions & (1 << ST_SNOWY_PLAINS)) + !(gClearedMissions & (1 << ST_SUNKEN_LIBRARY)) + !(gClearedMissions & (1 << ST_GIANT_ELEVATOR));
        }
        if (left <= 1) {
          MsgWin_Continue(MSG_ONLY_THIS_MISSION);
          g->mode[3]++;
          return;
        }
        MsgWin_Continue(MSG_LOOK_AT_OTHER_MISSIONS);
        g->mode[3] = 6;
      }
      return;
    }
    // ボスの顔アイコンを消して, オペレーターへの質問に戻る
    case 10: {
      if (IS_MSG_BUSY()) return;
      CloseMissionSelect(*(VFX**)g->scene.raw);
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 11: {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        return;
      }
      MsgWin_ShowChoice(0xF);
      g->unk_008[1] = 0;
      g->mode[3] = 5;
      return;
    }
    // 選んだミッションのステージに出発する
    case 12: {
      if (gStageRun.vm.active & VM_ACTIVE) return;
      g->save.stageID = sMissionStageIDs[g->frames];
      Progress_Store(&g->save.progress);
      StoreZeroStatus(g->z2, &g->save.status);
      MissionScore_Reset(g->save.stageID, &g->save.totalScore);
      StageRun_Init(g->save.stageID);
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      return;
    }
    // フリーラン: 「どこに転送しますか?」と聞く
    case 13: {
      MsgWin_ShowChoice(0x32);
      g->frames = 0;
      g->unk_006 = 0;
      g->unk_008[0] = 0;
      g->unk_008[1] = 15;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // フリーランのステージ選択, クリア済みのステージを並べて上下で選ぶ
    case 14: {
      s16 stages[16];
      s16 n;
      if (IS_MSG_BUSY()) return;
      n = 0;
      for (i = 0; i < FREE_STAGE_COUNT; i++) {
        if (gClearedMissions & (1 << sFreeRunStageIDs[i])) {
          stages[n] = i;
          n++;
        }
      }
      if ((g->frames < n - 1) && (gInput[0].repeat & DPAD_DOWN)) {
        PlaySound(SE_CURSOR);
        g->frames++;
      }
      if ((g->frames > 0) && (gInput[0].repeat & DPAD_UP)) {
        PlaySound(SE_CURSOR);
        g->frames--;
      }
      if (g->frames < g->unk_006) g->unk_006 = g->frames;
      if (g->frames > g->unk_006 + 1) g->unk_006 = g->frames - 1;
      for (i = 0; i < n; i++) {
        s8 y = (i - g->unk_006) * 2;
        if (0 <= y && y <= 2) {
          TextPrinter_Print(STRING(sFreeRunStageNames[stages[i]]), 10 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + y);
        }
      }
      TextPrinter_Print(STRING(STR_CURSOR), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + ((g->frames - g->unk_006) * 2));
      if (!(++g->unk_008[0] & 0x10)) {
        if (g->unk_006 != 0) {
          TextPrinter_PrintJIS(Unicode_CursorUp, 28 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2);
        }
        if (g->unk_006 < n - 2) {
          TextPrinter_PrintJIS(Unicode_CursorDown, 28 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 5);
        }
      }
      if (g->unk_008[1] != 0) {
        g->unk_008[1]--;
        return;
      }
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        MsgWin_ShowChoice(0xF);
        g->unk_008[1] = 0;
        g->mode[3] = 5;
        return;
      }
      if (gInput[0].pressed & A_BUTTON) {
        PlaySound(SE_YES);
        g->frames = stages[g->frames];
        g->mode[3]++;
      }
      return;
    }
    // フリーラン: 選んだステージの確認
    case 15: {
      MsgWin_ShowChoice(FreeRunStageConfirmMsgIDs[g->frames]);
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 16: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][8]);
          MSG->flags |= MSG_FLAG_TERMINATE;
          g->mode[3]++;
          return;
        }
        g->mode[3] = 0xD;
      }
      return;
    }
    // フリーランのステージに出発する
    case 17: {
      if (gStageRun.vm.active & VM_ACTIVE) return;
      g->save.stageID = sFreeRunStageIDs[g->frames];
      Progress_Store(&g->save.progress);
      StoreZeroStatus(g->z2, &g->save.status);
      MissionScore_Reset(g->save.stageID, &g->save.totalScore);
      StageRun_Init(g->save.stageID);
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      return;
    }
    // ミッション選択画面の準備 (case 5 のミッションを選ぶときと同じ)
    case 18: {
      {
        s32 first, last;
        u8 x, x4;
        MsgWin_Continue(MSG_SHOW_SELECTABLE_MISSIONS);
        first = FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) ? 4 : 0;
        x = FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE);
        g->frames = g->unk_006 = FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE) ? first + (x + 3) : first + x;
        last = FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) ? 6 : 3;
        x4 = FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE) * 4;
        g->unk_008[0] = FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE) ? last + (x4 + 1) : last + x4;
        *(VFX**)g->scene.raw = NULL;
      }
      g->mode[3] = 6;
      return;
    }
    // アンダー・アルカディアのクリア後: バイル研究所に向かうかを聞く (初回はスクリプトを流してから)
    case 19: {
      if (FLAG(gRunProgress.progress.flags, FLAG_22)) {
        MsgWin_Continue(MSG_TRANSFER_TO_X_COORDS);
        g->mode[3] = 0x15;
        return;
      }
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][20]);
      MSG->flags |= MSG_FLAG_TERMINATE;
      g->mode[3]++;
      FALLTHROUGH;
    }
    case 20: {
      if (gStageRun.vm.active & VM_ACTIVE) return;
      SET_FLAG(gRunProgress.progress.flags, FLAG_22);
      MsgWin_ShowChoice(0x2D);
      g->unk_008[1] = 0;
      g->mode[3] = 0x16;
      return;
    }
    case 21: {
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(0x2D);
      g->unk_008[1] = 0;
      g->mode[3]++;
      return;
    }
    // バイル研究所に向かうかの答え
    case 22: {
      if (IS_MSG_BUSY()) return;
      if ((i = handleWrapTwoChoice(g)) != 0) {
        if (i > 0) {
          VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][6]);
          MSG->flags |= MSG_FLAG_TERMINATE;
          g->mode[3] = 0x17;
          return;
        }
        MsgWin_ShowChoice(0xF);
        g->unk_008[1] = 0;
        g->mode[3] = 5;
      }
      return;
    }
    // バイル研究所に出発する
    case 23: {
      if (gStageRun.vm.active & VM_ACTIVE) return;
      g->save.stageID = ST_WEILS_LABO;
      Progress_Store(&g->save.progress);
      StoreZeroStatus(g->z2, &g->save.status);
      MissionScore_Reset(g->save.stageID, &g->save.totalScore);
      StageRun_Init(g->save.stageID);
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      return;
    }
    // メッセージを閉じて, オペレーターへの質問に戻る
    case 24: {
      if (IS_MSG_BUSY()) return;
      MsgWin_ShowChoice(0xF);
      g->unk_008[1] = 0;
      g->mode[3] = 5;
      return;
    }
    // 洗脳イベント中: アンダー・アルカディアに出発する
    case 25: {
      if (gStageRun.vm.active & VM_ACTIVE) return;
      g->save.stageID = ST_SUB_ARCADIA;
      Progress_Store(&g->save.progress);
      StoreZeroStatus(g->z2, &g->save.status);
      MissionScore_Reset(g->save.stageID, &g->save.totalScore);
      StageRun_Init(g->save.stageID);
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      return;
    }
  }
}

static const u8 sMissionStageIDs[MISSION_COUNT] = {
    ST_VOLCANO,
    ST_OCEAN,
    ST_REPAIR_FACTORY,
    ST_OLD_RESIDENTIAL,
    ST_TWILIGHT_DESERT,
    ST_ANATRE_FOREST,
    ST_ICE_BASE,
    ST_AREA_X2,
    ST_E_FACILITY,
    ST_SNOWY_PLAINS,
    ST_SUNKEN_LIBRARY,
    ST_GIANT_ELEVATOR,
};

static const StringID sMissionDescStrings[MISSION_COUNT] = {
    STR_MISSION_DESC(0),
    STR_MISSION_DESC(1),
    STR_MISSION_DESC(2),
    STR_MISSION_DESC(3),
    STR_MISSION_DESC(4),
    STR_MISSION_DESC(5),
    STR_MISSION_DESC(6),
    STR_MISSION_DESC(7),
    STR_MISSION_DESC(8),
    STR_MISSION_DESC(9),
    STR_MISSION_DESC(10),
    STR_MISSION_DESC(11),
};

static const MsgID MissionSummaryMsgIDs[MISSION_COUNT] = {
    0x0014,
    0x0016,
    0x0018,
    0x001A,
    0x001C,
    0x001E,
    0x0020,
    0x0022,
    0x0024,
    0x0026,
    0x0028,
    0x002A,
};

static const MsgID MissionAskMsgIDs[MISSION_COUNT] = {
    0x0015,
    0x0017,
    0x0019,
    0x001B,
    0x001D,
    0x001F,
    0x0021,
    0x0023,
    0x0025,
    0x0027,
    0x0029,
    0x002B,
};

static const u8 sFreeRunStageIDs[FREE_STAGE_COUNT] = {
    1,
    2,
    3,
    4,
    5,
    6,
    7,
    8,
    9,
    10,
    11,
    12,
    13,
    14,
    15,
};

static const StringID sFreeRunStageNames[FREE_STAGE_COUNT] = {
    STR_STAGE_NAME(0),
    STR_STAGE_NAME(1),
    STR_STAGE_NAME(2),
    STR_STAGE_NAME(3),
    STR_STAGE_NAME(4),
    STR_STAGE_NAME(5),
    STR_STAGE_NAME(6),
    STR_STAGE_NAME(7),
    STR_STAGE_NAME(8),
    STR_STAGE_NAME(9),
    STR_STAGE_NAME(10),
    STR_STAGE_NAME(11),
    STR_STAGE_NAME(12),
    STR_STAGE_NAME(13),
    STR_STAGE_NAME(14),
};

static const MsgID FreeRunStageConfirmMsgIDs[FREE_STAGE_COUNT] = {
    0x0033,
    0x0034,
    0x0035,
    0x0036,
    0x0037,
    0x0038,
    0x0039,
    0x003A,
    0x003B,
    0x003C,
    0x003D,
    0x003E,
    0x003F,
    0x0040,
    0x0041,
};
