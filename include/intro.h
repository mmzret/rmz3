#ifndef __INCLUDE_INTRO_H__
#define __INCLUDE_INTRO_H__

#include "global.h"
#include "input_bits.h"

struct Process;

// どのデモプレイを再生するかを決める
//  bit0:    0なら デモプレイ1(プロローグ)、 1ならデモプレイ2(最初の4ステージのお手本)
//  bit1..2: デモプレイ2の場合(bit0 = 1) にどのステージでのデモプレイを流すか
//  bit4.. : 不使用
typedef u16 DemoFlag;

// 起動からタイトル画面までの流れ (mode[0]), Process_Intro の関数表の添字
enum IntroMode {
  INTRO_CAPCOM_INTI,      // カプコンとインティのロゴ
  INTRO_COME_BACK_TITLE,  // ソフトリセットやデモプレイのあとでタイトル画面に戻る
  INTRO_DEMO_PLAY1,       // デモプレイ1 (プロローグ)
  INTRO_DEMO_PLAY2,       // デモプレイ2 (最初の4ステージのお手本)
  INTRO_TITLE_SCREEN,     // タイトル画面
  INTRO_START_MAIN_GAME,  // "はじめから" か "つづきから" でゲームを始める
  INTRO_MINIGAME,         // ミニゲームを選んで遊ぶ
};

typedef struct Intro {
  u8 unk_00[4];        // 0x000
  u8 mode[4];          // 0x004, mode[0] は enum IntroMode
  s16 titleFrame;      // 0x008, タイトル画面用のフレームカウンタ
  s16 frame;           // 0x00A
  u32 rng;             // 0x00C
  u16 saveOK;          // 0x010, ストーリーのセーブデータが正常
  DemoFlag demoID;     // 0x012, see DemoFlag
  u8 unk_14[544];      // 0x014
  u8 fadeInFrame;      // 0x234, フェードインのフレーム数, タイトルのアニメーションでは 64 まで (フィルタはその半分), タイトル画面では 32 まで (フィルタは FILTER_WHITE - これ)
  u8 fadeOutTimer;     // 0x235, フェードアウトの残りフレーム数, 白へ向かうか黒へ向かうかは使う所による
  bool8 eCardActive;   // 0x236, e カードの通信が進んでいる (Intro_UpdateECardSession が 0 以外を返した) か
  u8 unk_237;          // 0x237
  u8 cursor;           // 0x238, Selected on Titlescreen (0: NewGame, 1: Continue, 2: Minigame)
  u8 pad_239[3];       // 0x239
  u16 openingBgFrame;  // 0x23C, オープニングの背景のアニメーションのフレーム数, 352 を過ぎると背景が暗くなっていく
  u16 unk_23e;         // 0x23E
  union {
    struct {
      s16 logoFrame;  // 0x240, Intro_AssembleLogo でロゴを組み立て始めてからのフレーム数
      u8 unk_242;     // 0x242, Intro_DrawLogoLetters が step を変えるときに 0 にする
      u8 logoStep;    // 0x243, ロゴの文字を置いている段階 (Intro_DrawLogoLetters の step), 10 はまだ置いていない
    } title;
    struct {
      u8 cursor;   // 0x240, カーソルのある行
      u8 count;    // 0x241, 解禁したミニゲームの数 (行の数)
      u8 id;       // 0x242, カーソルのあるミニゲーム
      u8 unk_243;  // 0x243
    } minigame;
  } work;              // 0x240, タイトルとミニゲームの選択で使い方が変わる
  s16 portraitFrame;   // 0x244, Intro_SlideZeroPortrait で絵を滑らせ始めてからのフレーム数 (96 で止まる)
  u8 portraitMode;     // 0x246, Intro_SlideZeroPortrait の mode (どの絵をどう滑らせているか), 10 はまだ出していない
  u8 unk_247;          // 0x247
  u16 demoKeyIdx;      // 0x248, 例: 08385714 のidx (080ebe84)
  u8 demoKeyFrame;     // 0x24A, 現在の DemoKeyIdx で経過したフレーム
  u8 demoKeyFrameEnd;  // 0x24B, .demoKeyFrame がこの値と等しくなったら次のidxへ
  union {
    struct {
      InputBits prevKey;  // 0x24C, デモプレイ 2: 前のフレームに入れたお手本の入力
      u16 prevInput;      // 0x24E, デモプレイ 2: 前のフレームの本当のキー入力, A/B/START を押した瞬間を見てデモをやめる
    } demo;
    s32 cardResult;      // 0x24C, タイトル画面: e カードを読んだ結果, 負なら失敗
  } demoOrCard;          // 0x24C, デモプレイとタイトル画面で使い方が変わる
  u8 cardEState;         // 0x250, Intro_UpdateECardSession の状態
  u8 eCardTimer;         // 0x251, e カードの接続を待つ残りフレーム数 (60 から数える)
  bool8 eCardReceiving;  // 0x252, e カードの通信をデータ受信用に初期化したか (0 ならハンドシェイク用)
  u8 eCardRequest;       // 0x253, Intro_UpdateECardSession への要求, 1: カードを読む, 2: やめる
} Intro;
static_assert(sizeof(Intro) == 596);

extern Intro gIntro;  // 0x02030900

void Process_Intro(struct Process* p);
void Process_Game(struct Process* p);

void Intro_SetMode(Intro* intro, u32 mode);

#endif  // __INCLUDE_INTRO_H__
