#include "blend.h"
#include "camera.h"
#include "game.h"
#include "game/play.h"
#include "game/play/field.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "input.h"
#include "msg_window.h"
#include "palette.h"
#include "palette_animation.h"
#include "solid.h"
#include "spawn.h"
#include "stage/sunken_library.h"
#include "stagerun.h"
#include "strings.h"
#include "text.h"

Solid* CreateScriptActor(Solid* e, u8 kind);

extern const u32 gStageTilesetOffsets[];  // 0x087044B0

static const MsgID SearchReactionTexts[4];
static const DiskIDu8 SunkenSecretDisks[4];
static const StringID sSearchItemNames[4];
static const MsgID AfterSearchMsgIDs[4];

// 0x080F2620
// 水没した図書館の検索マシン, まだ取っていないデータを選ぶと, そのデータのある部屋にカメラを移して見せる
// 今の下書きは 32 命令少ない, case 5 と 8 のカメラへの代入を CAM-> でなく gStageRun.vm.camera の直書きにすると 3 命令差まで近づき, 残りは主にレジスタ割り当て (case 0 と 2 のディスクを数えるループ, case 5 と 8 のカメラ) と case 3 の SELF_REL_PTR(...) + 5 の定数の畳み方
// 数え上げの三項演算子化は悪化
NON_MATCH void FieldEvent_SunkenLibrarySearch(GameState* g) {
#ifdef NONMATCHING_C
  s16 i;
  switch (g->mode[3]) {
    // まだ取っていないデータの数に応じてゼロがリアクションする
    case 0: {
      s16 n;
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        break;
      }
      n = -1;
      for (i = 0; i < 4; i++) {
        if (!(IS_DISK_UNLOCKED(gStageDiskManager.disk, SunkenSecretDisks[i]))) n++;
      }
      MsgWin_Continue(SearchReactionTexts[n]);
      StartPaletteAnimation(PANIM_151, 0);
      StartPaletteAnimation(PANIM_152, 0);
      g->mode[3]++;
      FALLTHROUGH;
    }
    // 「どのデータを検索しますか?」と聞く
    case 1: {
      if (IS_MSG_BUSY()) break;
      MsgWin_ShowChoice(0xF07);
      g->frames = 0;
      g->unk_006 = 0;
      g->unk_008[0] = 0;
      g->unk_008[1] = 15;
      g->mode[3]++;
      FALLTHROUGH;
    }
    // まだ取っていないデータを並べて上下で選ぶ
    case 2: {
      s16 disks[16];
      s16 n;
      if (IS_MSG_BUSY()) break;
      n = 0;
      for (i = 0; i < 4; i++) {
        if (!(IS_DISK_UNLOCKED(gStageDiskManager.disk, SunkenSecretDisks[i]))) {
          disks[n] = i;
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
          TextPrinter_Print(STRING(sSearchItemNames[disks[i]]), 10 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + y);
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
        break;
      }
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        MSG->flags |= MSG_FLAG_HIDE_TEXT;
        g->mode[3] = 3;
        break;
      }
      if (gInput[0].pressed & A_BUTTON) {
        PlaySound(SE_YES);
        MSG->flags |= MSG_FLAG_HIDE_TEXT;
        MSG->flags |= MSG_FLAG_TERMINATE;
        gStageRun.vm.transition = TRANSITION_OUT;
        g->frames = disks[g->frames];
        g->mode[3] = 5;
      }
      break;
    }
    // やめたとき: 検索の演出を止めて背景の色を戻す
    case 3: {
      if (IS_MSG_BUSY()) break;
      RemovePaletteAnimation(PANIM_151);
      RemovePaletteAnimation(PANIM_152);
      LoadGraphic(&((const ColorGraphic*)SELF_REL_PTR(&gStageTilesetOffsets[ST_OCEAN]) + 5)->g, (void*)0x4000);
      LoadPalette(&((const ColorGraphic*)SELF_REL_PTR(&gStageTilesetOffsets[ST_OCEAN]) + 5)->pal, 0);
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
    // 暗転したら, 選んだデータのある部屋にカメラを移す
    case 5: {
      Coords32* room;
      Camera* cam;
      if (gStageRun.vm.transition != TRANSITION_NONE) break;
      gSpawnManager.spawnDisabled |= 1;
      room = SunkenLibrary_GetRoomCoord(g->frames);
      cam = CAM;
      Camera_SetMode(cam, CM3);
      cam->chaseMode = CHASE_MODE_B3;
      cam->counter = 0;
      cam->player = room;
      CAM->pos.x = room->x;
      CAM->pos.y = room->y;
      CAM->dx = 0, CAM->dy = 0;
      gStageRun.vm.transition = TRANSITION_IN;
      g->sunkinLibCursor = NULL;
      g->mode[3]++;
      break;
    }
    // 部屋にカーソルを出して, 何があるかを話す
    case 6: {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, 16);
      if (g->sunkinLibCursor == NULL) g->sunkinLibCursor = CreateScriptActor((Solid*)SunkenLibrary_GetRoomCoord(g->frames), ACTOR_SEARCH_CURSOR);
      if (gStageRun.vm.transition != TRANSITION_NONE) break;
      MsgWin_ShowMessage(AfterSearchMsgIDs[g->frames]);
      g->mode[3]++;
      break;
    }
    case 7: {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, 16);
      if (IS_MSG_OPEN()) break;
      gStageRun.vm.transition = TRANSITION_OUT;
      g->mode[3]++;
      break;
    }
    // 暗転したら, カーソルを消してカメラをゼロに戻す
    case 8: {
      Entity* z;
      Coords32* c;
      Camera* cam;
      Solid* cursor;
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(0, 16);
      if (gStageRun.vm.transition != TRANSITION_NONE) break;
      z = gStageRun.vm.actors[0].entity;
      c = &z->pos;
      cursor = g->sunkinLibCursor;
      if (cursor != NULL) {
        cursor->flags &= ~DISPLAY;
        cursor->flags &= ~FLIPABLE;
        EXIT_BODY(cursor);
        SET_SOLID_ROUTINE(cursor, ENTITY_DISAPPEAR);
      }
      cam = CAM;
      Camera_SetMode(cam, CM6);
      cam->chaseMode = CHASE_MODE_B3;
      cam->counter = 0;
      cam->player = c;
      CAM->pos.x = c->x;
      CAM->pos.y = c->y;
      CAM->dx = 0, CAM->dy = 0;
      gStageRun.vm.transition = TRANSITION_IN;
      g->mode[3]++;
      break;
    }
    case 9: {
      if (gStageRun.vm.transition != TRANSITION_NONE) break;
      gSpawnManager.spawnDisabled &= ~1;
      g->mode[3] = 1;
      break;
    }
  }
  StepPaletteAnimation(PANIM_151);
  StepPaletteAnimation(PANIM_152);
#else
  INCFUNC("asm/func/FieldEvent_SunkenLibrarySearch.inc");
#endif
}

/**
 * @brief 図書館で検索マシンで検索した時のゼロのリアクション
 * @note idx = まだ取得してないデータ数-1
 */
static const MsgID SearchReactionTexts[4] = {0x0F06, 0x0F05, 0x0F04, 0x0F03};

static const DiskIDu8 SunkenSecretDisks[4] = {DISK_ID(DISK_FILE_D), DISK_ID(DISK_FILE_K), DISK_ID(DISK_FILE_J), DISK_ID(DISK_FILE_L)};

// 検索マシンの選択肢に並べるデータの名前 (SunkenSecretDisks と同じ順)
static const StringID sSearchItemNames[4] = {STR_SUNKEN_LIB_FILE(0), STR_SUNKEN_LIB_FILE(1), STR_SUNKEN_LIB_FILE(2), STR_SUNKEN_LIB_FILE(3)};

/*
  xxx ノ データガ アル
  エリアヲ サーチシマシタ
  サイド ジョウホウガ
  ヒツヨウナ トキハ
  コンソールヲ シラベテクダサイ
*/
static const MsgID AfterSearchMsgIDs[4] = {0x0F08, 0x0F09, 0x0F0A, 0x0F0B};
