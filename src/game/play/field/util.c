#include "game.h"
#include "game/play/field.h"
#include "global.h"
#include "input.h"
#include "msg_window.h"
#include "text.h"

// 「はい / いいえ」の 2 択でカーソルを動かして描く, はいなら 1, いいえなら -1, B なら -2, まだ選んでいなければ 0 を返す
s16 handleWrapTwoChoice(GameState* g) {
  // Handle Dpad input
  if (gInput[0].repeat & DPAD_DOWN) {
    PlaySound(SE_CURSOR);
    g->unk_008[1] = (g->unk_008[1] + 1) & 1;
  }
  if (gInput[0].repeat & DPAD_UP) {
    PlaySound(SE_CURSOR);
    g->unk_008[1] = (g->unk_008[1] + 1) & 1;
  }

  TextPrinter_Print(STRING(STR_CURSOR), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + 2 + (g->unk_008[1] * 2));  // Draw the cursor: "▷"

  // Handle A/B input
  if (gInput[0].pressed & B_BUTTON) {
    PlaySound(SE_NO);
    return -2;
  }
  if (gInput[0].pressed & A_BUTTON) {
    PlaySound(SE_YES);
    if (g->unk_008[1] == 0) return 1;
    return -1;
  }
  return 0;
}

// 0x080F32F8
s16 handleWrapThreeChoice(GameState* g) {
  // Handle Dpad input
  if (gInput[0].repeat & DPAD_DOWN) {
    PlaySound(SE_CURSOR);
    g->unk_008[1] = (g->unk_008[1] + 1) % 3;
  }
  if (gInput[0].repeat & DPAD_UP) {
    PlaySound(SE_CURSOR);
    g->unk_008[1] = (g->unk_008[1] + 2) % 3;
  }

  TextPrinter_Print(STRING(STR_CURSOR), 8 - IS_MSG_SHIFTED(MSG) * 7, MSG->y8 + (g->unk_008[1] * 2));  // Draw the cursor: "▷"

  // Handle A/B input
  if (gInput[0].pressed & B_BUTTON) {
    PlaySound(SE_NO);
    return -2;
  }
  if (gInput[0].pressed & A_BUTTON) {
    PlaySound(SE_YES);
    return g->unk_008[1] + 1;
  }
  return 0;
}

/**
 * @brief セーブデータの1行分のテキストを描画する
 * @param idx Save sector index (0..)
 * @param rank 0: F, 1: E, 2: D, 3: C, 4: B, 5: A, 6: S
 * @param playTime プレイ時間 (フレーム単位)
 * @param lap 何周目か (0: 1周目, 1: 2周目, ...)
 * @param mode 0: Normal, 1: Hardmode, 2: Ultimate
 * @param y8 メッセージウィンドウの上端から何行目に描くか (タイル単位)
 * @details ▷${idx+1} レベル${rank} ${playTime} ${lap} ${mode}, e.g.  ▷1 レベルS 01:21'20 2 H
 * @note FieldEvent_ManageSaveData のスロット一覧で使う, 顔アイコンの位置に合わせて x を寄せる (Play_SystemSaveScreen では Play_PrintSaveDataRow を使う)
 * @note 0x080F33B8
 */
void PrintSaveDataRow(u8 idx, u8 rank, u32 playTime, u8 lap, u8 mode, u8 y8) {
  u8 x;
  x = 9 - IS_MSG_SHIFTED(MSG) * 7;
  y8 += MSG->y8;
  TextPrinter_Print(gStrNumber(1 + idx), x, y8);                               // ${idx+1}
  TextPrinter_Print(STRING(STR_RANK(rank)), x + 2, y8);                        // レベル${rank}
  TextPrinter_Print(gStrNumber(playTime / (60 * 60 * 60 * 10)), x + 7, y8);    // Hour (digit 10)
  TextPrinter_Print(gStrNumber((playTime / (60 * 60 * 60)) % 10), x + 8, y8);  // Hour (digit 1)
  TextPrinter_Print(STRING(STR_COLON), x + 9, y8);                             // :
  TextPrinter_Print(gStrNumber((playTime / (60 * 60 * 10)) % 6), x + 10, y8);  // Minute (digit 10)
  TextPrinter_Print(gStrNumber((playTime / (60 * 60)) % 10), x + 11, y8);      // Minute (digit 1)
  TextPrinter_Print(STRING(STR_MINUTE_MARK), x + 12, y8);                      // '
  TextPrinter_Print(gStrNumber((playTime / (60 * 10)) % 6), x + 13, y8);       // Second (digit 10)
  TextPrinter_Print(gStrNumber((playTime / 60) % 10), x + 14, y8);             // Second (digit 1)
  if (lap > 0) {
    if (lap > 9) TextPrinter_Print(gStrNumber((u8)(lap / 10)), x + 16, y8);
    TextPrinter_Print(gStrNumber((u8)(lap % 10)), x + 17, y8);
  }
  if (mode == 1) {  // H (Hardmode)
    TextPrinter_Print(STRING(STR_HARD_MARK), x + 18, y8);
  } else if (mode == 2) {  // U (Ultimate mode)
    TextPrinter_Print(STRING(STR_ULTIMATE_MARK), x + 18, y8);
  }
}
