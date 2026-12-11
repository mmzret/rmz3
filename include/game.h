#ifndef __INCLUDE_GAME_H__
#define __INCLUDE_GAME_H__

#include "bg.h"
#include "blend.h"
#include "cyberelf_collection.h"
#include "entity_pool.h"
#include "game/disk_analysis.h"
#include "game/menu.h"
#include "game/minigame.h"
#include "gba/gba.h"
#include "player_status.h"
#include "progress.h"
#include "renderer.h"
#include "result.h"
#include "score.h"
#include "types.h"
#include "window.h"

// gGameState.mode[0]
enum {
  SCENE_PLAY = 0,
  SCENE_MENU = 1,  // スタートメニュー
  SCENE_DEX = 2,   // "シークレットディスクのカイセキ"のシーン
  SCENE_MINIGAME = 3,
};

typedef struct GameSaveData {
  u16 lap;                  // 0x00, 何周目か
  u16 gameMode;             // 0x02, ゲームモード (GAMEMODE_NORMAL, GAMEMODE_HARD, GAMEMODE_ULTIMATE)
  u16 stageID;              // 0x04
  u16 savedRank;            // 0x06, ラン開始時のランクの写し, ゲームオーバーで gScore.total->rank に戻す
  u8 unk_08[8];             // 0x08, 16バイトパディング?
  u32 rng;                  // 0x10
  Progress progress;        // 0x14, ゲームの進行状況 (gGameState.save.progress は addr:0x02036DD0)
  Progress savedProgress;   // 0x68, ラン開始時の .progress をここに保存しておく (ゲームオーバーのときに .progress にこれを戻す)
  u32 disk[12];             // 0xBC, 180 枚分, gStageDiskManager.disk からバイト単位で読み書きし, 0 始まりの ID が 4i + k のディスクは i バイト目の bit k が入手済み (IS_DISK_UNLOCKED), bit k + 4 が解析済み (IS_DISK_ANALYZED)
  u32 savedDisk[12];        // 0xEC, ラン開始時の .disk の写し, ゲームオーバーで戻す
  u32 elf[19];              // 0x11C, エルフ 1 体につき 1 バイト (ELF_FLAG_*), gElfFlags からバイト単位で読み書きする
  u32 savedElf[19];         // 0x168, ラン開始時の .elf の写し, ゲームオーバーで戻す
  TotalScore totalScore;    // 0x1B4, ゲーム全体を通じた戦績 (gScore.total が指す)
  PlayerStatus status;      // 0x204, 最後にセーブした時点のプレイヤーのステータス, ロードで Player に写し, セーブで Player から写す
  PlayerAsset playerAsset;  // 0x234, StageRun_Load 時における PlayerAsset コンティニュー時に使う
  u8 unused_240[16];        // 0x240, padding
} GameSaveData;             // 592 bytes
static_assert(sizeof(GameSaveData) == 592);

typedef union SceneGameState {
  u8 raw[256];
  MenuState menu;  // SCENE_MENU
  ResultState result;
  MinigameState mg;  // SCENE_MINIGAME
  DiskDexState dex;  // SCENE_DEX
} SceneGameState;
static_assert(sizeof(SceneGameState) == 256);

typedef struct GameState {
  u8 mode[4];                              // 0x0000 (addr:0x02030B60)
  s16 frames;                              // 0x0004 (addr:0x02030B64)
  s16 unk_006;                             // 0x0006 (addr:0x02030B66), GameOver時のカーソル位置 (それ以外の用途は不明)
  s16 unk_008[2];                          // 0x0008 (addr:0x02030B68)
  bool32 softResetEnabled;                 // 0x000C (addr:0x02030B6C), TRUE の間 A+B+START+SELECT でソフトリセットできる, チップ交換の通信中は FALSE
  BgMapEntry bg0[1024];                    // 0x0010 (addr:0x02030B70), BG0(HUD や　メッセージウィンドウ) のBGマップバッファ
  EntityHeader entityHeaders[10];          // 0x0810 (addr:0x02031370), index は include/constants/entity.h の ENTITY_XXX と対応
  Renderer rendererMain;                   // 0x09A0 (addr:0x02031500), ゲームプレイ中の描画に使う Renderer (ステージ と Entity の両方を描画する)
  Renderer rendererUI;                     // 0x0BAC (addr:0x0203170C), UI画面(スタートメニュー、リザルト画面など)で Widget を描画する用の Renderer
  ViewCenter viewCenterUI;                 // 0x0DB8 (addr:0x02031918), rendererUI 用の ViewCenter, unk_0dc4 を指す
  Coords32 unk_0dc4;                       // 0x0DC4 (addr:0x02031924), UI画面でのWidgetの描画中心, 基本的に PIXEL(120), PIXEL(80) だが、スタートメニューのスライド時などにはWidgetも一緒にスクロールするために変化させたりする
  SceneGameState scene;                    // 0x0DCC (addr:0x0203192C), 256 bytes
  Solid* sunkinLibCursor;                  // 0x0ECC (addr:0x02031A2C)
  u8 unk_0ed0[8];                          // 0x0ED0 (addr:0x02031A30)
  BgMapEntry menuBgMap1[1024];             // 0x0ED8 (addr:0x02031A38)
  BgMapEntry menuBgMap2[1024];             // 0x16D8 (addr:0x02032238), menuBgMap1 とくっつけて u16[2048] にした方がいいかも (ExSkillPage_Init などでまとめて転送されるので)
  u32 fieldFrame;                          // 0x1ED8 (addr:0x02032A38), フィールドやミニゲームに入ってからのフレーム数, 入るときに 0xFFFFFFFF にして毎フレーム増やすので最初のフレームが 0
  bool16 inMenu;                           // 0x1EDC (addr:0x02032A3C)
  u16 unk_1ede;                            // 0x1EDE (addr:0x02032A3E)
  WramBlendRegister savedBlendRegister;    // 0x1EE0 (addr:0x02032A40)
  WramWindowRegister savedWindowRegister;  // 0x1EE8 (addr:0x02032A48)
  u8 unk_1ef8[352];                        // 0x1EF8 (addr:0x02032A58)
  u8 savedObjVRAM[16 * 1024];              // 0x2058 (addr:0x02032BB8)
  rgb555 savedObjPal[256];                 // 0x6058 (addr:0x02036BB8)
  u32 savedColor0;                         // 0x6258 (addr:0x02036DB8), SaveGraphicState でここに 色番号0(透明色)が退避される
  GameSaveData save;                       // 0x625C (addr:0x02036DBC)
  Player* z2;                              // 0x64AC (addr:0x0203700C)
  Player* z3;                              // 0x64B0 (addr:0x02037010)
} GameState;
static_assert(sizeof(GameState) == 25780);

extern GameState gGameState;  // 0x02030B60

void SetGameMode(GameState* g, u32 mode);

typedef void (*GameLoopFunc)(GameState*);

#endif  // __INCLUDE_GAME_H__
