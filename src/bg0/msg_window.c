#include "msg_window.h"

#include "bg.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "graphics/dialog.h"
#include "input.h"
#include "memory.h"
#include "messages.h"
#include "palette.h"
#include "sound.h"
#include "text.h"
#include "trig.h"
#include "window.h"

// 0xF3 val
#define CHAR_WINDOW 0xF3
#define CHAR_ANSWER 0xF4
#define CHAR_F5 0xF5
#define CHAR_F6 0xF6
#define CHAR_TOP 0xFA
#define CHAR_BOTTOM 0xFB

#define MUGSHOT_TILEID 608
#define MSGBOX_TILEID 704

MsgWindow gMsgWin;  // 0x020308D0

static const u16* const sMsgOffsetTable[MB_COUNT];

static const u32 sVramOffsets[2];  // [mugshot, msgbox]

extern const Graphic gGraphic_MsgBox0;

static void MsgWin_ResetMessage(MsgContext* t);
static void MsgWin_ReadControlCodes(MsgContext* t);
static void MsgWin_UpdateMessage(MsgContext* t);
static bool32 MsgWin_IsMugshotChanged(MsgContext* t);

static const char* const sMsgTable[MB_COUNT];

// sMsgTable[t>>8] + sMsgOffsetTable[t>>8][t&0xFF]
static inline char* GetMsg(MsgID t) {
  char** _table = (char**)sMsgTable;
  char** table = &_table[t >> 8];
  const u16 ofs = (sMsgOffsetTable[t >> 8])[t & 0xFF];
  return &((*table)[ofs]);
}

/**
 * @brief メッセージウィンドウを初期化し, 描画先の BG マップを設定する
 * @param bgmap 描画先の BG0 のマップ
 */
void MsgWin_Reset(void* bgmap) {
  gTextPrinter.area.x = 0;
  gTextPrinter.area.w = 30;
  gTextPrinter.area.y = 0;
  gTextPrinter.area.h = 22;
  gMsgWin.frame = 0;
  gMsgWin.buffer = bgmap;
  gMsgWin.message.state.u32 = 0;
  MSG->mode = MSG_MODE_NONE;
}

/**
 * @brief 出しているメッセージを 1 フレーム進める
 * @note メッセージを出していなくても毎フレーム呼ばれる
 */
void MsgWin_Update(void) {
  gMsgWin.frame++;
  MsgWin_UpdateMessage(MSG);
}

// メッセージウィンドウの表示範囲に使うウィンドウ 0 を切る
static void UNUSED MsgWin_DisableWin0(void) { gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON; }

// 選択肢付きのメッセージを新しく出す, MsgWin_ShowChoice と違って出している途中のメッセージは引き継がない
static void UNUSED MsgWin_ShowChoiceNew(MsgID n) {
  MsgContext* t;
  MsgWin_Show(n, AUTO_ADVANCE_IMMEDIATELY);
  t = MSG;
  t->flags |= MSG_FLAG_CHOICE;
}

/**
 * @brief メッセージを出し, 出し終えたらボタンを待つ
 * @param n 出すメッセージ
 */
void MsgWin_ShowMessage(MsgID n) {
  MsgWin_Show(n, AUTO_ADVANCE_OFF);
  return;
}

/**
 * @brief メッセージを出す, 何かを手に入れたときの知らせ (MB_ITEM_GET) なら効果音も鳴らす
 * @param t 出すメッセージ
 * @param autoAdvanceFrames 出し終えてから自動で進むまでのフレーム数, AUTO_ADVANCE_OFF ならボタンを待つ
 */
void MsgWin_Show(MsgID t, u16 autoAdvanceFrames) {
  MsgContext* w = MSG;

  char* s = GetMsg(t);
  if ((t & 0xFF00) == (MB_ITEM_GET << 8)) {
    if (t == MSG_GOT_DISK) {
      PlaySound(SE_GAIN_DISK);
    } else {
      PlaySound(SE_NOTIFICATION);
    }
  }
  w->start = s;
  w->autoAdvanceFrames = autoAdvanceFrames;
  MsgWin_ResetMessage(w);
  MsgWin_ReadControlCodes(w);
  if (w->mugshot != 0) {
    (w->state).u32 = MSG_STYLE_MUGSHOT;
  } else {
    (w->state).u32 = MSG_STYLE_INLINE;
  }
}

/**
 * @brief 選択肢付きのメッセージを出し, 出し終えたらすぐ選択待ち (MSG_MODE_CHOICE) に移る
 * @param t 出すメッセージ
 * @note 顔アイコン付きのメッセージを出している途中なら, そのウィンドウのまま続ける
 */
void MsgWin_ShowChoice(MsgID t) {
  MsgContext* w = MSG;
  w->start = GetMsg(t);
  w->autoAdvanceFrames = AUTO_ADVANCE_IMMEDIATELY;
  if ((w->state).u8[0] == MSG_STYLE_MUGSHOT) {
    w->next = w->start;
    w->mode = MSG_MODE_TYPING;
    (w->state).u8[1] = 5;
  } else {
    MsgWin_ResetMessage(w);
    MsgWin_ReadControlCodes(w);
    if (w->mugshot != 0) {
      (w->state).u32 = MSG_STYLE_MUGSHOT;
    } else {
      (w->state).u32 = MSG_STYLE_INLINE;
    }
  }
  w->flags = MSG_FLAG_CHOICE;
}

/**
 * @brief MsgWin_ShowChoice と同じだが, 出し終えたらボタンを待つ, 2 択ならカーソルを出して選ばせる
 * @param n 出すメッセージ
 */
void MsgWin_Continue(MsgID n) {
  MsgWin_ShowChoice(n);
  MSG->autoAdvanceFrames = 0;
}

/**
 * @brief 結果のメッセージを画面下に出す
 * @param t 出すメッセージ
 * @param ng TRUE なら失敗の効果音, FALSE なら通知の効果音を鳴らす
 */
void MsgWin_ShowResult(MsgID t, bool16 ng) {
  MsgContext* w = MSG;

  char* s = GetMsg(t);
  if (!ng) {
    PlaySound(SE_NOTIFICATION);
  } else {
    PlaySound(SE_NOT_ALLOWED);
  }
  w->start = (char*)s;
  w->autoAdvanceFrames = 0;
  MsgWin_ResetMessage(w);
  MsgWin_ReadControlCodes(w);
  (w->state).u32 = MSG_STYLE_RESULT;
}

// メッセージの進行状態を初期値に戻す
static void MsgWin_ResetMessage(MsgContext* t) {
  t->flags = 0;
  t->mode = MSG_MODE_TYPING;
  t->mugshot = 0;
  t->mugshotRight = 0;
  t->selection = 0;
  t->nextLabel = 0;
  t->y8 = 1;
  t->current = t->start;
  t->next = NULL;
}

/**
 * @brief メッセージの先頭の制御文字を読み, 顔アイコン, 表示位置, 次に続くメッセージ (選択肢の分岐先) を決める
 * @note 0x080EA830
 */
static void MsgWin_ReadControlCodes(MsgContext* t) {
  char* s = t->current;
  char label = 0xFF;
  char label2 = 0xFF;
  t->nextIfSecond = NULL;
  while (*s < CHAR_NEXT) {
    if (*s == CHAR_WINDOW) {
      char c = *(++s);
      t->mugshot = c >> 1;
      t->mugshotRight = c & 1;
    } else if (*s == CHAR_F5) {
      s++;
      label = *s;
    } else if (*s == CHAR_F6) {
      s++;
      label2 = *s;
    } else if (*s == CHAR_TOP) {
      t->y8 = 1;
    } else if (*s == CHAR_BOTTOM) {
      t->y8 = 13;
    }
    s++;
  }

  if (label != 0xFF) {
    t->nextLabel = label;  // 今の所 必ず 0x09 が来る
    for (s = t->start; *s < 0xFF; s++) {
      if (s[0] == CHAR_ANSWER && s[1] == label) {
        t->next = s + 2;
        break;
      }
    }
    if (*s == 0xFF) t->next = NULL;
  } else {
    t->next = (*s <= CHAR_NEXT) ? ++s : NULL;
  }
  if (label2 != 0xFF) {
    t->selection = (t->selection >> 4) | (1 << 4);
    for (s = t->start; *s < 0xFF; s++) {
      if (s[0] == CHAR_ANSWER && s[1] == label2) {
        t->nextIfSecond = s + 2;
        break;
      }
    }
  }
}

// ボタンで先へ進めたか, 会話を強制終了されたか (強制終了はボタンが押されたのと同じに扱う)
#define IS_MSG_SKIPPED(pressed) ((pressed) || (MSG->flags & MSG_FLAG_TERMINATE))

// 文字を隠していなければ, 今の部分の文字を描き直す
#define REDRAW_MSG_TEXT(t)                                                                                       \
  {                                                                                                              \
    if (!(MSG->flags & MSG_FLAG_HIDE_TEXT)) TextPrinter_Print((t)->current, 8 - IS_MSG_SHIFTED(t) * 7, (t)->y8); \
  }

typedef void (*TextFunc)(MsgContext*);

static void MsgWin_UpdateNone(MsgContext* t);
static void MsgWin_UpdateMugshot(MsgContext* t);
static void MsgWin_UpdateInline(MsgContext* t);
static void MsgWin_UpdateResult(MsgContext* t);

/**
 * @brief メッセージの状態 (TWS_*) に応じた処理を 1 フレーム進める
 * @note メッセージウィンドウがなくても毎フレーム呼ばれる
 * @note 0x080EA8E8
 */
static void MsgWin_UpdateMessage(MsgContext* t) {
  static const TextFunc routine[] = {
      [MSG_STYLE_NONE] = MsgWin_UpdateNone,
      [MSG_STYLE_MUGSHOT] = MsgWin_UpdateMugshot,
      [MSG_STYLE_INLINE] = MsgWin_UpdateInline,
      [MSG_STYLE_RESULT] = MsgWin_UpdateResult,
  };  // 0x083767A8
  (routine[(t->state).u8[0]])(t);
}

// 次に続くメッセージで, 顔アイコンかその向きが変わるか
static bool32 MsgWin_IsMugshotChanged(MsgContext* t) {
  char* s = t->next;
  bool32 result = FALSE;
  for (; *s < CHAR_NEXT; s++) {
    if (*s == CHAR_WINDOW) {
      s++;
      if (*s != ((t->mugshot << 1) | t->mugshotRight)) {
        result = TRUE;
      }
    }
  }
  return result;
}

/**
 * @brief Load msgbox and mugshot tile data into VRAM
 * @note 0x080EA930
 */
static void MsgWin_LoadTiles(MsgContext* t, u8 mugshot) {
  // msgbox
  if (gSystemSaveData.messageWindow == 0) {
    RequestGraphicTransfer(&gGraphic_MsgBox0, (void*)CHAR_BASE(0) + sVramOffsets[1]);
  } else {
    // e-card: msgbox
    RequestGraphicTransfer(DIALOG_GRAPHIC(57, gSystemSaveData.messageWindow), (void*)CHAR_BASE(0) + sVramOffsets[1]);
    LoadPalette(DIALOG_PALETTE(57, gSystemSaveData.messageWindow), 0);
  }
  // mugshot
  if ((t->mugshot != NO_MUGSHOT) && (mugshot != 0)) {
    RequestGraphicTransfer(DIALOG_GRAPHIC(0, mugshot), (void*)CHAR_BASE(0) + sVramOffsets[0]);
    LoadPalette(DIALOG_PALETTE(0, mugshot), 32);
  }
}

static const u16 sTilemap_MugshotLeft[];
static const u16 sTilemap_MugshotRight[];

/**
 * @brief Draw mugshot tilemap
 * @note タイルデータは MsgWin_LoadTiles でVRAMにロードする
 * @note 0x080EA9F0
 */
static void MsgWin_DrawMugshot(MsgContext* t) {
  s16 i;
  u16* bgmap = gMsgWin.buffer;

  if (gMsgWin.message.state.u8[0] == MSG_STYLE_MUGSHOT && (t->mugshot != NO_MUGSHOT)) {
    if (t->mugshotRight == 0) {
      bgmap += 1 + (t->y8 * 32);
      for (i = 0; i < 6; i++, bgmap += 32) {
        CopyMemory((void*)&sTilemap_MugshotLeft[6 * i], bgmap, 6 * sizeof(u16));
      }
    } else {
      bgmap += 23 + (t->y8 * 32);
      for (i = 0; i < 6; i++, bgmap += 32) {
        CopyMemory((void*)&sTilemap_MugshotRight[6 * i], bgmap, 6 * sizeof(u16));
      }
    }
  }
}

/**
 * @brief 顔アイコン付きメッセージのウィンドウの枠を描き, 文字を描く範囲を設定する (テキスト自体は描画しない)
 * @param progress 開く演出の進み具合 (0..64), サインで横幅を広げる
 * @note 0x080EAA7C
 */
// 残差は上下の縁を描く所のレジスタ割り当て (原典は y8 を r6 に持ったまま FillMemory をまたぎ, (w8 + 2) * 2 をスタックに置く) と, その影響で 4 命令
// 上下の縁を static inline にする, y8 を s32 にするのは試済で悪化か変化なし
NON_MATCH void MsgWin_DrawMugshotWindow(MsgContext* t, u16 progress) {
#ifdef NONMATCHING_C
  s16 w8, x8;
  u8 y8 = t->y8;
  BgMapEntry* bgmap = gMsgWin.buffer;

  if (t->mugshot == NO_MUGSHOT) {
    w8 = (SIN(progress) * 7) >> 6;
    if (!t->mugshotRight) {
      x8 = 1;
    } else {
      x8 = 29 - w8;
    }
    gWindowRegBuffer.winH.half[0] = WIN_RANGE2((x8 * 8) - 3, (((x8 + w8) * 8) + 3) & 0xFF);
    FillMemory(MSGBOX_TILEID + 5, &bgmap[(y8 - 1) * 32 + x8 - 1], (w8 + 2) * 2);
    FillMemory(MSGBOX_TILEID + 6, &bgmap[(y8 + 6) * 32 + x8 - 1], (w8 + 2) * 2);
    bgmap = &bgmap[(y8 - 1) * 32 + x8 - 1];

    // ウィンドウの左端
    bgmap[0 * 32] = MSGBOX_TILEID + 1;
    bgmap[1 * 32] = MSGBOX_TILEID + 2;
    bgmap[2 * 32] = MSGBOX_TILEID + 7;
    bgmap[3 * 32] = MSGBOX_TILEID + 7;
    bgmap[4 * 32] = MSGBOX_TILEID + 7;
    bgmap[5 * 32] = MSGBOX_TILEID + 7;
    bgmap[6 * 32] = MSGBOX_TILEID + 3;
    bgmap[7 * 32] = MSGBOX_TILEID + 4;
    // ウィンドウの右端
    bgmap += w8 + 1;
    bgmap[0 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 1);
    bgmap[1 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 2);
    bgmap[2 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
    bgmap[3 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
    bgmap[4 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
    bgmap[5 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
    bgmap[6 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 3);
    bgmap[7 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 4);
  } else {
    w8 = (Q8_MUL_FLOOR(SIN(progress), 176) + 55) >> 3;
    if (!t->mugshotRight) {
      x8 = 1;
    } else {
      x8 = 29 - w8;
    }
    gWindowRegBuffer.winH.half[0] = WIN_RANGE2((x8 * 8) - 3, (((x8 + w8) * 8) + 3) & 0xFF);
    FillMemory(MSGBOX_TILEID + 5, &bgmap[(y8 - 1) * 32 + x8 - 1], (w8 + 2) * 2);
    FillMemory(MSGBOX_TILEID + 6, &bgmap[(y8 + 6) * 32 + x8 - 1], (w8 + 2) * 2);
    bgmap = &bgmap[(y8 - 1) * 32 + x8 - 1];

    if (!t->mugshotRight) {
      // 顔アイコンの枠 (左)
      bgmap[0 * 32] = MSGBOX_TILEID + 8;
      bgmap[1 * 32] = MSGBOX_TILEID + 9;
      bgmap[2 * 32] = MSGBOX_TILEID + 12;
      bgmap[3 * 32] = MSGBOX_TILEID + 12;
      bgmap[4 * 32] = MSGBOX_TILEID + 12;
      bgmap[5 * 32] = MSGBOX_TILEID + 12;
      bgmap[6 * 32] = MSGBOX_TILEID + 10;
      bgmap[7 * 32] = MSGBOX_TILEID + 11;
      FillMemory(MSGBOX_TILEID + 18, &bgmap[1], 12);
      FillMemory(MSGBOX_TILEID + 19, &bgmap[7 * 32 + 1], 12);
      bgmap[0 * 32 + 7] = MSGBOX_TILEID + 13;
      bgmap[1 * 32 + 7] = MSGBOX_TILEID + 14;
      bgmap[2 * 32 + 7] = MSGBOX_TILEID + 17;
      bgmap[3 * 32 + 7] = MSGBOX_TILEID + 17;
      bgmap[4 * 32 + 7] = MSGBOX_TILEID + 17;
      bgmap[5 * 32 + 7] = MSGBOX_TILEID + 17;
      bgmap[6 * 32 + 7] = MSGBOX_TILEID + 15;
      bgmap[7 * 32 + 7] = MSGBOX_TILEID + 16;
      // ウィンドウの右端
      bgmap += w8 + 1;
      bgmap[0 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 1);
      bgmap[1 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 2);
      bgmap[2 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
      bgmap[3 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
      bgmap[4 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
      bgmap[5 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 7);
      bgmap[6 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 3);
      bgmap[7 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 4);
    } else {
      // 顔アイコンの枠 (右)
      bgmap += w8 - 6;
      bgmap[0 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 13);
      bgmap[1 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 14);
      bgmap[2 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 17);
      bgmap[3 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 17);
      bgmap[4 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 17);
      bgmap[5 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 17);
      bgmap[6 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 15);
      bgmap[7 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 16);
      // ウィンドウの左端
      bgmap -= w8 - 6;
      bgmap[0 * 32] = MSGBOX_TILEID + 1;
      bgmap[1 * 32] = MSGBOX_TILEID + 2;
      bgmap[2 * 32] = MSGBOX_TILEID + 7;
      bgmap[3 * 32] = MSGBOX_TILEID + 7;
      bgmap[4 * 32] = MSGBOX_TILEID + 7;
      bgmap[5 * 32] = MSGBOX_TILEID + 7;
      bgmap[6 * 32] = MSGBOX_TILEID + 3;
      bgmap[7 * 32] = MSGBOX_TILEID + 4;
      bgmap += w8 - 6;
      FillMemory(BGMAP_XFLIP | (MSGBOX_TILEID + 18), &bgmap[1], 12);
      FillMemory(BGMAP_XFLIP | (MSGBOX_TILEID + 19), &bgmap[7 * 32 + 1], 12);
      bgmap += 7;
      bgmap[0 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 8);
      bgmap[1 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 9);
      bgmap[2 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 12);
      bgmap[3 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 12);
      bgmap[4 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 12);
      bgmap[5 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 12);
      bgmap[6 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 10);
      bgmap[7 * 32] = BGMAP_XFLIP | (MSGBOX_TILEID + 11);
    }
    MsgWin_DrawMugshot(t);
  }
  gTextPrinter.area.x = x8;
  gTextPrinter.area.w = w8;
  gTextPrinter.area.y = y8;
  gTextPrinter.area.h = 6;
#else
  INCFUNC("asm/func/MsgWin_DrawMugshotWindow.inc");
#endif
}

// 0x080EAEFC
// インラインメッセージウィンドウの描画 (テキスト自体は描画しない)
static void MsgWin_DrawInlineWindow(MsgContext* t, u32 len) {
  s32 sin = ((SIN(len) * 7) >> 3) + 7;
  BgMapEntry* bgmap = gMsgWin.buffer;

  WramWindowRegister* w = &gWindowRegBuffer;
  s32 x8 = sin >> 3;                                      // ウィンドウの幅(8ドット単位)
  (w->winH).half[0] = 0x400 | (((x8 << 3) + 12) & 0xFF);  // x1 = 4, x2 = 4 + ((x8+1) * 8)

  // ウィンドウの内側
  if (x8 != 0) {
    FillMemory((MSGBOX_TILEID + 5), &bgmap[512 + 1], x8 << 1);
    FillMemory((MSGBOX_TILEID + 6), &bgmap[512 + (3 * 32) + 1], x8 << 1);
  }

  // ウィンドウの左端
  bgmap[512 + (0 * 32)] = (MSGBOX_TILEID + 1);
  bgmap[512 + (1 * 32)] = (MSGBOX_TILEID + 2);
  bgmap[512 + (2 * 32)] = (MSGBOX_TILEID + 3);
  bgmap[512 + (3 * 32)] = (MSGBOX_TILEID + 4);
  // ウィンドウの右端
  bgmap[512 + (0 * 32) + (1 + x8)] = BGMAP_XFLIP | (MSGBOX_TILEID + 1);
  bgmap[512 + (1 * 32) + (1 + x8)] = BGMAP_XFLIP | (MSGBOX_TILEID + 2);
  bgmap[512 + (2 * 32) + (1 + x8)] = BGMAP_XFLIP | (MSGBOX_TILEID + 3);
  bgmap[512 + (3 * 32) + (1 + x8)] = BGMAP_XFLIP | (MSGBOX_TILEID + 4);
}

/**
 * @brief 会話中でない時 (MsgWin_UpdateMessage は会話してなくても毎フレーム呼ばれるため)
 * @note 0x080EAFD8
 */
static void MsgWin_UpdateNone(MsgContext* t) { t->mode = MSG_MODE_NONE; }

// 顔アイコン付きのメッセージを, ウィンドウが開いてから 1 文字ずつ出し, 閉じるまで進める
// 0x080EAFE0
static void MsgWin_UpdateMugshot(MsgContext* t) {
  switch ((t->state).u8[1]) {
    case 0: {
      MsgWin_LoadTiles(t, t->mugshot);
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SET_SHADOW_BGOFS(0, 0, 0);
      gPaletteManager.buf[0] = RGB_BLACK;
      gWindowRegBuffer.dispcnt |= DISPCNT_WIN0_ON;
      gWindowRegBuffer.winin[0] = WININ_WIN0_BG0;
      gWindowRegBuffer.winin[2] |= 1;
      gWindowRegBuffer.winin[1] |= 1;
      t->len = 0;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 1: {
      t->mode = MSG_MODE_TYPING;
      gWindowRegBuffer.winV.half[0] = WIN_RANGE2(((t->y8 * 8) - 2), (((t->y8 + 6) * 8) + 2) & 0xFF);
      MsgWin_DrawMugshotWindow(t, (u16)t->len);
      t->len += 4;
      if (t->len < 64) break;
      if (!t->mugshotRight) {
        gWindowRegBuffer.winH.half[0] = WIN_RANGE(9, 232);
      } else {
        gWindowRegBuffer.winH.half[0] = WIN_RANGE(7, 231);
      }
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 2: {
      t->len = String_GetLength(t->current);
      t->printed = 1;
      t->timer = 4;
      (t->state).u8[2] = 0;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 3: {
      MsgWin_DrawMugshotWindow(t, 64);
      if (t->autoAdvanceFrames == AUTO_ADVANCE_OFF || (t->flags & MSG_FLAG_CHOICE)) {
        if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) (t->state).u8[2] = 1;
      }
      if (IS_MSG_SKIPPED((t->state).u8[2] != 0)) t->timer = 0;
      TextPrinter_PrintPartial(t->current, 8 - IS_MSG_SHIFTED(t) * 7, t->y8, t->printed);
      String_Skip(t->current, t->printed - 1);
      if (--t->timer == -1) {
        t->printed++;
        if ((t->state).u8[2] != 0) t->printed += 3;
        if (t->printed < t->len) {
          t->timer = 3;
        } else {
          t->timer = 0;
          t->mode = MSG_MODE_WAIT;
          (t->state).u8[1]++;
        }
      }
      break;
    }
    case 4: {
      MsgWin_DrawMugshotWindow(t, 64);
      REDRAW_MSG_TEXT(t);
      t->timer++;
      if (t->autoAdvanceFrames != AUTO_ADVANCE_OFF) {
        if ((t->timer <= t->autoAdvanceFrames) && !(t->flags & MSG_FLAG_TERMINATE)) break;
      } else {
        if (t->nextIfSecond) {
          t->mode = MSG_MODE_SELECT;
          if (gInput[0].repeat & (DPAD_UP | DPAD_DOWN)) {
            PlaySound(SE_CURSOR);
            if ((t->selection & 0xF0) == 0x20) {
              t->selection = (t->selection & 0xF) | 0x10;
            } else {
              t->selection = (t->selection & 0xF) | 0x20;
            }
          }
          // 選んでいる方の選択肢の左にカーソル (▷) を出す
          TextPrinter_Print(STRING(STR_CURSOR), 8 - IS_MSG_SHIFTED(t) * 7, t->y8 + 2 + (((t->selection & 0xF0) == 0x20) ? 2 : 0));
          if (t->flags & MSG_FLAG_CANCEL) {
            PlaySound(SE_NO);
          } else {
            if (gInput[0].pressed & A_BUTTON) {
              (t->state).u8[1]++;
              PlaySound(SE_YES);
            }
            break;
          }
        } else {
          if ((t->timer & 0x10) == 0) TextPrinter_PrintJIS(gAsciiCaret, 28 - (t->mugshotRight * 7), t->y8 + 5);
          if (!IS_MSG_SKIPPED(gInput[0].pressed & (A_BUTTON | B_BUTTON))) break;
        }
      }
      (t->state).u8[1]++;
      break;
    }
    case 5: {
      if (!(t->flags & MSG_FLAG_TERMINATE)) {
        if (t->flags & MSG_FLAG_CHOICE) {
          if (t->nextIfSecond && (t->flags & MSG_FLAG_CANCEL)) {
            t->next = NULL;
            t->nextIfSecond = NULL;
          }
          if (!t->next) {
            MsgWin_DrawMugshotWindow(t, 64);
            REDRAW_MSG_TEXT(t);
            t->mode = MSG_MODE_CHOICE;
            break;
          }
        }
        if (t->nextIfSecond && ((t->selection & 0xF0) == 0x20)) t->next = t->nextIfSecond;
        if (t->next && !MsgWin_IsMugshotChanged(t)) {
          MsgWin_DrawMugshotWindow(t, 64);
          t->current = t->next;
          MsgWin_ReadControlCodes(t);
          t->mode = MSG_MODE_TYPING;
          (t->state).u8[1] = 2;
          break;
        }
      }
      t->mode = MSG_MODE_CLOSING;
      t->len = 64;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 6: {
      t->len -= 4;
      REDRAW_MSG_TEXT(t);
      MsgWin_DrawMugshotWindow(t, t->len);
      if (t->len != 0) break;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 7: {
      if (t->next && !(t->flags & MSG_FLAG_TERMINATE)) {
        t->current = t->next;
        MsgWin_ReadControlCodes(t);
        (t->state).u8[1] = 0;
      } else {
        (t->state).u8[1]++;
      }
      break;
    }
    case 8: {
      gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
      gWindowRegBuffer.winin[2] |= 1;
      gWindowRegBuffer.winin[1] |= 1;
      (t->state).u32 = 0;
      gTextPrinter.area.x = 0;
      gTextPrinter.area.w = 30;
      gTextPrinter.area.y = 0;
      gTextPrinter.area.h = 22;
      break;
    }
    default: {
      break;
    }
  }
}

// 画面下のメッセージを, ウィンドウが開いてから 1 文字ずつ出し, 閉じるまで進める
// 0x080EB474
static void MsgWin_UpdateInline(MsgContext* t) {
  switch ((t->state).u8[1]) {
    case 0: {
      MsgWin_LoadTiles(t, t->mugshot);
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SET_SHADOW_BGOFS(0, 0, 0);
      gPaletteManager.buf[0] = RGB_BLACK;
      gWindowRegBuffer.dispcnt |= DISPCNT_WIN0_ON;
      gWindowRegBuffer.winin[0] = WININ_WIN0_BG0;
      gWindowRegBuffer.winin[2] |= 1;
      gWindowRegBuffer.winin[1] |= 1;
      gWindowRegBuffer.winV.half[0] = WIN_RANGE(134, 154);
      t->len = 0;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 1: {
      MsgWin_DrawInlineWindow(t, (u16)t->len);
      t->len += 4;
      if (t->len < 64) break;
      gWindowRegBuffer.winH.half[0] = WIN_RANGE(16, 224);
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 2: {
      t->mode = MSG_MODE_TYPING;
      t->len = String_GetLength(t->current);
      t->printed = 1;
      t->timer = 4;
      (t->state).u8[2] = 0;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 3: {
      MsgWin_DrawInlineWindow(t, 64);
      if (t->autoAdvanceFrames == AUTO_ADVANCE_OFF || (t->flags & MSG_FLAG_CHOICE)) {
        if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) (t->state).u8[2] = 1;
      }
      if (IS_MSG_SKIPPED((t->state).u8[2] != 0)) t->timer = 0;
      TextPrinter_PrintPartial(t->current, 1, 17, t->printed);
      String_Skip(t->current, t->printed - 1);
      if (--t->timer == -1) {
        t->printed++;
        if ((t->state).u8[2] != 0) t->printed += 3;
        if (t->printed < t->len) {
          t->timer = 3;
        } else {
          t->timer = 0;
          t->mode = MSG_MODE_WAIT;
          (t->state).u8[1]++;
        }
      }
      break;
    }
    case 4: {
      MsgWin_DrawInlineWindow(t, 64);
      TextPrinter_Print(t->current, 1, 17);
      t->timer++;
      if (t->autoAdvanceFrames != AUTO_ADVANCE_OFF) {
        if ((t->timer <= t->autoAdvanceFrames) && !(t->flags & MSG_FLAG_TERMINATE)) break;
      } else {
        if ((t->timer & 0x10) == 0) TextPrinter_PrintJIS(gAsciiCaret, 28, 18);
        if (!IS_MSG_SKIPPED(gInput[0].pressed & (A_BUTTON | B_BUTTON))) break;
      }
      (t->state).u8[1]++;
      break;
    }
    case 5: {
      MsgWin_DrawInlineWindow(t, 64);
      if (!(t->flags & MSG_FLAG_TERMINATE)) {
        if (t->flags & MSG_FLAG_CHOICE) {
          if (!t->next) {
            TextPrinter_Print(t->current, 1, 17);
            t->mode = MSG_MODE_CHOICE;
            break;
          }
        } else if (!t->next) {
          goto _NEXT;
        }
        t->current = t->next;
        MsgWin_ReadControlCodes(t);
        t->mode = MSG_MODE_TYPING;
        (t->state).u8[1] = 2;
        break;
      }
    _NEXT:
      t->mode = MSG_MODE_CLOSING;
      t->len = 64;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 6: {
      t->len -= 4;
      if (t->len == 0) {
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
        gWindowRegBuffer.winin[2] |= 1;
        gWindowRegBuffer.winin[1] |= 1;
        (t->state).u32 = 0;
      } else {
        MsgWin_DrawInlineWindow(t, (u16)t->len);
      }
      break;
    }
    default: {
      break;
    }
  }
}

/**
 * @brief 画面下に結果のメッセージを出す (MsgWin_ShowResult)
 * @note 0x080EB6E8
 */
static void MsgWin_UpdateResult(MsgContext* t) {
  switch ((t->state).u8[1]) {
    case 0: {
      MsgWin_LoadTiles(t, t->mugshot);
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SET_SHADOW_BGOFS(0, 0, 0);
      gPaletteManager.buf[0] = RGB_BLACK;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 1: {
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 2: {
      t->mode = MSG_MODE_TYPING;
      t->len = String_GetLength(t->current);
      t->printed = 1;
      t->timer = 4;
      (t->state).u8[2] = 0;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 3: {
      if (t->autoAdvanceFrames == AUTO_ADVANCE_OFF || (t->flags & MSG_FLAG_CHOICE)) {
        if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) (t->state).u8[2] = 1;
      }
      if (IS_MSG_SKIPPED((t->state).u8[2] != 0)) t->timer = 0;
      TextPrinter_PrintPartial(t->current, 1, 18, t->printed);
      String_Skip(t->current, t->printed - 1);
      if (--t->timer == -1) {
        t->printed++;
        if ((t->state).u8[2] != 0) t->printed += 3;
        if (t->printed < t->len) {
          t->timer = 3;
        } else {
          t->timer = 0;
          t->mode = MSG_MODE_WAIT;
          (t->state).u8[1]++;
        }
      }
      break;
    }

    case 4: {
      TextPrinter_Print(t->current, 1, 18);
      t->timer++;
      if (t->autoAdvanceFrames != AUTO_ADVANCE_OFF) {
        if ((t->timer <= t->autoAdvanceFrames) && !(t->flags & MSG_FLAG_TERMINATE)) break;
      } else {
        if ((t->timer & 0x10) == 0) TextPrinter_PrintJIS(gAsciiCaret, 28, 19);
        if (!IS_MSG_SKIPPED(gInput[0].pressed & (A_BUTTON | B_BUTTON))) break;
      }
      (t->state).u8[1]++;
      break;
    }

    case 5: {
      if (!(t->flags & MSG_FLAG_TERMINATE)) {
        if (t->flags & MSG_FLAG_CHOICE) {
          if (!t->next) {
            TextPrinter_Print(t->current, 1, 18);
            t->mode = MSG_MODE_CHOICE;
            break;
          }
        } else if (!t->next) {
          goto _NEXT;
        }
        t->current = t->next;
        MsgWin_ReadControlCodes(t);
        t->mode = MSG_MODE_TYPING;
        (t->state).u8[1] = 2;
        break;
      }
    _NEXT:
      t->mode = MSG_MODE_CLOSING;
      (t->state).u8[1]++;
      FALLTHROUGH;
    }
    case 6: {
      (t->state).u32 = 0;
      break;
    }
    default: {
      break;
    }
  }
}

extern const u16 MsgOfs_System[];
extern const u16 MsgOfs_ItemGet[];
extern const u16 MsgOfs_NPC[];
extern const u16 MsgOfs_Spacecraft[];
extern const u16 MsgOfs_Volcano[];
extern const u16 MsgOfs_OceanHighwayRuins[];
extern const u16 MsgOfs_WeaponRepairFactory[];
extern const u16 MsgOfs_OldResidential[];
extern const u16 MsgOfs_MissileFactory[];
extern const u16 MsgOfs_TwilightDesert[];
extern const u16 MsgOfs_AnatreForest[];
extern const u16 MsgOfs_IceBase[];
extern const u16 MsgOfs_AreaX2[];
extern const u16 MsgOfs_EnergyFactory[];
extern const u16 MsgOfs_SnowyPlains[];
extern const u16 MsgOfs_SunkenLibrary[];
extern const u16 MsgOfs_GiantElevator[];
extern const u16 MsgOfs_SubArcadia[];
extern const u16 MsgOfs_WeilLabo[];
extern const u16 MsgOfs_RBase[];

// clang-format off
static const u16* const sMsgOffsetTable[MB_COUNT] = {
  [MB_SYSTEM]          = MsgOfs_System,
  [MB_ITEM_GET]        = MsgOfs_ItemGet,
  [MB_NPC]             = MsgOfs_NPC,
  [MB_SPACECRAFT]      = MsgOfs_Spacecraft,
  [MB_VOLCANO]         = MsgOfs_Volcano,
  [MB_OCEAN]           = MsgOfs_OceanHighwayRuins,
  [MB_REPAIR_FACTORY]  = MsgOfs_WeaponRepairFactory,
  [MB_OLD_RESIDENTIAL] = MsgOfs_OldResidential,
  [MB_MISSILE]         = MsgOfs_MissileFactory,
  [MB_TWILIGHT_DESERT] = MsgOfs_TwilightDesert,
  [MB_ANATRE_FOREST]   = MsgOfs_AnatreForest,
  [MB_ICE_BASE]        = MsgOfs_IceBase,
  [MB_AREA_X2]         = MsgOfs_AreaX2,
  [MB_EFACILITY]       = MsgOfs_EnergyFactory,
  [MB_SNOWY_PLAINS]    = MsgOfs_SnowyPlains,
  [MB_SUNKEN_LIB]      = MsgOfs_SunkenLibrary,
  [MB_GIANT_ELEVATOR]  = MsgOfs_GiantElevator,
  [MB_SUB_ARCADIA]     = MsgOfs_SubArcadia,
  [MB_WEIL_LABO]       = MsgOfs_WeilLabo,
  [MB_RBASE]           = MsgOfs_RBase,
}; // 0x083767B8
// clang-format on

extern const char Msg_System[];
extern const char Msg_ItemGet[];
extern const char Msg_NPC[];
extern const char Msg_Spacecraft[];
extern const char Msg_Volcano[];
extern const char Msg_OceanHighwayRuins[];
extern const char Msg_WeaponRepairFactory[];
extern const char Msg_OldResidential[];
extern const char Msg_MissileFactory[];
extern const char Msg_TwilightDesert[];
extern const char Msg_AnatreForest[];
extern const char Msg_IceBase[];
extern const char Msg_AreaX2[];
extern const char Msg_EnergyFactory[];
extern const char Msg_SnowyPlains[];
extern const char Msg_SunkenLibrary[];
extern const char Msg_GiantElevator[];
extern const char Msg_SubArcadia[];
extern const char Msg_WeilLabo[];
extern const char Msg_RBase[];

// clang-format off
static const char* const sMsgTable[MB_COUNT] = {
  [MB_SYSTEM]          = Msg_System,
  [MB_ITEM_GET]        = Msg_ItemGet,
  [MB_NPC]             = Msg_NPC,
  [MB_SPACECRAFT]      = Msg_Spacecraft,
  [MB_VOLCANO]         = Msg_Volcano,
  [MB_OCEAN]           = Msg_OceanHighwayRuins,
  [MB_REPAIR_FACTORY]  = Msg_WeaponRepairFactory,
  [MB_OLD_RESIDENTIAL] = Msg_OldResidential,
  [MB_MISSILE]         = Msg_MissileFactory,
  [MB_TWILIGHT_DESERT] = Msg_TwilightDesert,
  [MB_ANATRE_FOREST]   = Msg_AnatreForest,
  [MB_ICE_BASE]        = Msg_IceBase,
  [MB_AREA_X2]         = Msg_AreaX2,
  [MB_EFACILITY]       = Msg_EnergyFactory,
  [MB_SNOWY_PLAINS]    = Msg_SnowyPlains,
  [MB_SUNKEN_LIB]      = Msg_SunkenLibrary,
  [MB_GIANT_ELEVATOR]  = Msg_GiantElevator,
  [MB_SUB_ARCADIA]     = Msg_SubArcadia,
  [MB_WEIL_LABO]       = Msg_WeilLabo,
  [MB_RBASE]           = Msg_RBase,
}; // 0x08376808
// clang-format on

static const u32 sVramOffsets[2] = {
    MUGSHOT_TILEID * TILE_SIZE_4BPP,
    MSGBOX_TILEID * TILE_SIZE_4BPP,
};  // 0x08376858

// clang-format off
static const u16 sTilemap_MugshotLeft[6*8] = {
    (BGMAP_PAL(1) | MUGSHOT_TILEID), (BGMAP_PAL(1) | (MUGSHOT_TILEID+1)), (BGMAP_PAL(1) | (MUGSHOT_TILEID+2)), (BGMAP_PAL(1) | (MUGSHOT_TILEID+3)), (BGMAP_PAL(1) | (MUGSHOT_TILEID+4)), (BGMAP_PAL(1) | (MUGSHOT_TILEID+5)), // row0
    0x1266, 0x1267, 0x1268, 0x1269, 0x126A, 0x126B, // row1
    0x126C, 0x126D, 0x126E, 0x126F, 0x1270, 0x1271, // row2
    0x1272, 0x1273, 0x1274, 0x1275, 0x1276, 0x1277, // row3
    0x1278, 0x1279, 0x127A, 0x127B, 0x127C, 0x127D, // row4
    0x127E, 0x127F, 0x1280, 0x1281, 0x1282, 0x1283, // row5
    0x1284, 0x1285, 0x1286, 0x1287, 0x1288, 0x1289, // row6 (unused, Z1 の mugshot が 8x8 だったのでその名残?)
    0x128A, 0x128B, 0x128C, 0x128D, 0x128E, 0x128F, // row7 (unused)
}; // 0x08376860
// clang-format on

// sTilemap_MugshotLeft を xflip しただけ
// clang-format off
static const u16 sTilemap_MugshotRight[6*8] = {
    (BGMAP_PAL(1) | BGMAP_XFLIP | (MUGSHOT_TILEID+5)), (BGMAP_PAL(1) | BGMAP_XFLIP | (MUGSHOT_TILEID+4)), (BGMAP_PAL(1) | BGMAP_XFLIP | (MUGSHOT_TILEID+3)), (BGMAP_PAL(1) | BGMAP_XFLIP | (MUGSHOT_TILEID+2)), (BGMAP_PAL(1) | BGMAP_XFLIP | (MUGSHOT_TILEID+1)), (BGMAP_PAL(1) | BGMAP_XFLIP | MUGSHOT_TILEID), // row0
    0x166B, 0x166A, 0x1669, 0x1668, 0x1667, 0x1666, // row1
    0x1671, 0x1670, 0x166F, 0x166E, 0x166D, 0x166C, // row2
    0x1677, 0x1676, 0x1675, 0x1674, 0x1673, 0x1672, // row3 
    0x167D, 0x167C, 0x167B, 0x167A, 0x1679, 0x1678, // row4 
    0x1683, 0x1682, 0x1681, 0x1680, 0x167F, 0x167E, // row5 
    0x1689, 0x1688, 0x1687, 0x1686, 0x1685, 0x1684, // row6 (unused)
    0x168F, 0x168E, 0x168D, 0x168C, 0x168B, 0x168A, // row7 (unused)
}; // 0x083768C0
// clang-format on
