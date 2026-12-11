#ifndef __INCLUDE_MSG_WINDOW_H__
#define __INCLUDE_MSG_WINDOW_H__

#include "gba/gba.h"
#include "types.h"

// MsgContext.flags
#define MSG_FLAG_CHOICE (1 << 0)     // 選択肢のメッセージ (MsgWin_ShowChoice), 出しきっても閉じずに mode を MSG_MODE_CHOICE にして止まり, 選ぶ処理は呼び出し側に任せる, 自動で進むときもボタンで文字送りを早められる
#define MSG_FLAG_TERMINATE (1 << 1)  // 立てると会話を途中で終わらせる
#define MSG_FLAG_CANCEL (1 << 2)     // メッセージの中の 2 択を B ボタンでやめた, SE_NO を鳴らし, 続きのメッセージを出さない
#define MSG_FLAG_HIDE_TEXT (1 << 3)  // ウィンドウの文字を描かない (ボタン待ちの間も閉じる途中も), 選んだ瞬間に文字を消すときに立てる

// MsgContext.mode, メッセージウィンドウの今の状態
enum MsgMode {
  MSG_MODE_NONE = 0,     // メッセージなし (閉じ終えた)
  MSG_MODE_TYPING = 1,   // 文字を 1 つずつ出している
  MSG_MODE_WAIT = 2,     // 出しきって ▼ でボタンを待っている
  MSG_MODE_SELECT = 3,   // メッセージの中の 2 択でカーソルを動かして選んでいる
  MSG_MODE_CHOICE = 4,   // 選択肢を出しきって止まっている, 選ぶ処理は呼び出し側 (MSG_FLAG_CHOICE)
  MSG_MODE_CLOSING = 5,  // ウィンドウを閉じている途中
};

#define MSG (&gMsgWin.message)  // 今ウィンドウに出しているメッセージの進行状態 (gMsgWin.message) を指す

// メッセージウィンドウが開いているか (メッセージを出し始めてから, 閉じ終えるまで TRUE), IS_MSG_BUSY と違って選択肢で止まっている間も TRUE
#define IS_MSG_OPEN() (MSG->mode != MSG_MODE_NONE)

// メッセージを出している途中か (選択肢のメッセージ (MSG_FLAG_CHOICE) を出しきって, 選ばせるところまで進んだら FALSE)
// 会話の処理はこれが TRUE の間は待ち, FALSE になったら次のメッセージを出すか, 選択肢の入力を受け付ける
#define IS_MSG_BUSY() ((MSG->mode != MSG_MODE_NONE) && (MSG->mode != MSG_MODE_CHOICE))

// MsgContext.autoAdvanceFrames
#define AUTO_ADVANCE_OFF 0          // 自動では進めず, ボタンを待つ
#define AUTO_ADVANCE_IMMEDIATELY 1  // 出し終えた次のフレームで進める (MsgWin_ShowChoice)

// MsgContext.mugshot
#define NO_MUGSHOT 1

// メッセージウィンドウの文字を左に寄せるか (顔アイコンが右側にある, または顔アイコンがないとき)
#define IS_MSG_SHIFTED(p) (((p)->mugshotRight || ((p)->mugshot == NO_MUGSHOT)) ? 1 : 0)

// MsgContext.state.u8[0], index of MsgWin_UpdateMessage's routine table
enum MsgStyle {
  MSG_STYLE_NONE = 0,     // 現在メッセージなし, MsgWin_UpdateNone
  MSG_STYLE_MUGSHOT = 1,  // 顔つきメッセージ, MsgWin_UpdateMugshot
  MSG_STYLE_INLINE = 2,   // 画面下メッセージ(inline), MsgWin_UpdateInline
  MSG_STYLE_RESULT = 3,   // 画面下の結果のメッセージ (MsgWin_ShowResult), MsgWin_UpdateResult
};

// 今ウィンドウに出しているメッセージの進行状態
typedef struct {
  u16 flags;              // 0x00, see MSG_FLAG_*
  u16 mode;               // 0x02, see MsgMode
  u8 mugshot;             // 0x04, 0: 画面下のメッセージ (MSG_STYLE_INLINE), 1: 顔アイコンのないウィンドウ (NO_MUGSHOT), 2 以上: 顔アイコンの番号
  u8 y8;                  // 0x05, ウィンドウの文字の 1 行目の位置 (8px のタイル単位), メッセージの先頭の制御文字で決まり, 上なら 1, 下なら 13
  bool8 mugshotRight;     // 0x06, 顔アイコンがウィンドウの右側か
  u8 selection;           // 0x07, 上位 4 ビットは今選んでいる選択肢 (0x10: 1 つ目, 0x20: 2 つ目), 下位 4 ビットは 1 つ前のメッセージで選んだもの (新しい 2 択に入るときに右へずらして残す)
  s32 autoAdvanceFrames;  // 0x08, 文字を出し終えてから自動で次へ進むまでのフレーム数, 0 ならボタンを待つ (AUTO_ADVANCE_*), 0x50 など
  State32 state;          // 0x0C, u8[0] は表示の仕方 (MsgStyle), u8[1] はその中の段階, u8[2] はボタンで文字送りを早めたか
  s16 len;                // 0x10, 普段は current の文字数, ウィンドウを開け閉めするアニメーションの間はウィンドウの大きさとしても使う (閉じるときに 64 から 4 ずつ減らす)
  s16 printed;            // 0x12, 出し終えた文字数
  s16 timer;              // 0x14, 次の文字を出すまでの待ちと, 出し終えてからの経過を数える
  s16 nextLabel;          // 0x16, 続きのメッセージの印の番号 (CHAR_F5 の次のバイト), start から同じ番号の CHAR_ANSWER を探して, その次を next にする
  char* start;            // 0x18, メッセージ全体の先頭 (MsgID で引いたもの), 分岐先の CHAR_ANSWER はここから探す
  char* current;          // 0x1C, 今ウィンドウに出している部分の先頭
  char* next;             // 0x20, 今の部分のあとに続けて出す部分, 無ければ NULL で, 閉じて終わる
  char* nextIfSecond;     // 0x24, 2 つ目の選択肢を選んだときに続くメッセージ
} MsgContext;
static_assert(sizeof(MsgContext) == 40);

// メッセージウィンドウ, 会話や選択肢のメッセージを 1 つずつ出す
typedef struct MsgWindow {
  u32 frame;           // 0x00, フレームカウンタ
  BgMapEntry* buffer;  // 0x04, (BG0の)BGマップのバッファ
  MsgContext message;  // 0x08
} MsgWindow;
static_assert(sizeof(MsgWindow) == 48);

extern MsgWindow gMsgWin;  // 0x020308D0

void MsgWin_Reset(void* bgmap);
void MsgWin_Update(void);
void MsgWin_ShowMessage(MsgID);
void MsgWin_Show(MsgID n, u16 autoAdvanceFrames);
void MsgWin_ShowChoice(MsgID);
void MsgWin_Continue(MsgID);
void MsgWin_ShowResult(MsgID t, bool16 ng);

#endif  // __INCLUDE_MSG_WINDOW_H__
