#ifndef __INCLUDE_STAGERUN_H__
#define __INCLUDE_STAGERUN_H__

#include "camera.h"
#include "entity.h"
#include "gba/gba.h"
#include "input_bits.h"
#include "stage/sunken_library.h"
#include "stage/volcano.h"
#include "types.h"
#include "vm.h"

struct Crossbyne;
struct Renderer;

// disk_id 番 (0 始まり) のシークレットディスクを入手済みなら 1
#define IS_DISK_UNLOCKED(flagbits, disk_id)                        \
  ({                                                               \
    const u8* _flagbits = (flagbits);                              \
    (((_flagbits[(disk_id) >> 2] & 0x0F) >> ((disk_id) & 3)) & 1); \
  })

// disk_id 番 (0 始まり) のシークレットディスクを解析済みなら 1
#define IS_DISK_ANALYZED(flagbits, disk_id)                     \
  ({                                                            \
    const u8* _flagbits = (flagbits);                           \
    ((_flagbits[(disk_id) >> 2] >> (4 + ((disk_id) & 3))) & 1); \
  })

#define UNLOCK_DISK(flagbits, disk_id)                      \
  {                                                         \
    u8* __flagbits = (flagbits);                            \
    (__flagbits)[(disk_id) >> 2] |= (1 << ((disk_id) & 3)); \
  }

#define LOCK_DISK(flagbits, disk_id)                         \
  {                                                          \
    u8* __flagbits = (flagbits);                             \
    (__flagbits)[(disk_id) >> 2] &= ~(1 << ((disk_id) & 3)); \
  }

#define SET_DISK_ANALYZED(flagbits, disk_id)                      \
  {                                                               \
    u8* __flagbits = (flagbits);                                  \
    (__flagbits)[(disk_id) >> 2] |= (1 << (((disk_id) & 3) + 4)); \
  }

// StageRun.missionStatus
#define MISSION_STAY (1 << 0)         // ランが有効な間にセットされるフラグ (このbitをクリアすると Play_EndRun が実行され、ランが終了する)
#define MISSION_B1 (1 << 1)           // ???
#define STOP_TIME_COUNT (1 << 2)      // クリアタイムとプレイ時間のカウントが止まる 参照: 080ee868
#define MISSION_PLAYER_DEAD (1 << 3)  // プレイヤー(ゼロ)が死ぬと MISSION_STAY のクリアと共に　セットされるフラグ
#define MISSION_SUCCESS (1 << 4)      // ミッションをクリア(というかボスが死ぬ) と MISSION_STAY のクリアと共に　セットされるフラグ
#define MISSION_ESCAPE (1 << 5)       // メニュー画面でエスケープを決定すると MISSION_STAY のクリアと共に セットされるフラグ
#define DISABLE_MENU (1 << 6)         // メニュー禁止(オメガにとどめ刺すとき？)
#define SKIPPABLE_CUTSCENE (1 << 7)   // すでに見たことのある(STARTボタンでスキップ可能な)イベントシーンの間にセットされる

// ステージの地形情報とは関係ない、ミッションで立つフラグやチェックポイントなど、プレイヤーロジック的なデータを管理する構造体　なんだけど　良い名前が思いつかない
typedef struct StageRun {
  u16 id;                     // 0x00, Stage ID, ResistanceBase_Init (0x080160BC) のように　レジスタンスベースにいるけど、 .id は ST_WEILS_LABO ということもある
  u8 checkpoint;              // 0x02, リトライ時の再開地点
  u8 checkpointResultScreen;  // 0x03
  InputBits input;            // 0x04, ゲームに渡すキー入力, VM_UpdateInput が gInput[0].held か vm->forcedKey から決める
  InputBits input2;           // 0x06, input の gInput[1] 版, gInput[1] はキーを読まないので forcedKey のとき以外は 0, 読む所は無い
  u16 missionStatus;          // 0x08, 上のマクロ参照
  u16 unk_0a;                 // 0x0A
  u32 frame;                  // 0x0C, チェックポイントに降り立ってからステージ内で経過したフレーム、リトライするとリセット
  VM vm;                      // 0x10
  struct Renderer* renderer;  // 0x178, 常に &gGameState.rendererMain
  u8 stageEventPhase;         // 0x17C
  u8 stageEventSubPhase;      // 0x17D, フェーズの中の段階
  u16 data;                   // 0x17E, ステージごとの作業用 (水没した図書館: 取ったデータのビット, 巨大エレベーター: 雑魚を出すタイマー, 火山: 出したクロスバインの数)
  u32 work32;                 // 0x180, ステージごとの作業用 (デモプレイ中の残りフレーム, 水没した図書館: 直近に取ったデータの番号 など)
  s32 remainingTimeFrame;     // 0x184, HUD に出す残り時間
  union {
    // この部分を使うのは今の所, 火山 と 水没した図書館 のステージのみ
    VolcanoRunSlot volcano[66];       // ST_VOLCANO
    SunkenLibraryRunState sunkenLib;  // ST_SUNKEN_LIBRARY
    u8 raw[264];
  } stage;  // 0x188, ステージ固有の状態
} StageRun;
static_assert(sizeof(StageRun) == 656);

typedef struct {
  u8* disk;                   // 0x0, GameSaveData.disk
  DiskIDu8 stageDiskIDs[10];  // 0x4, ステージ中で取得したシークレットディスクのIDの配列, フリーランしたときに今まで取ったディスクのIDがなかったのでステージランごとの記録
  u8 stageDiskCount;          // 0xE, ステージ中で取得したシークレットディスクの枚数
  u8 _;                       // 0xF, padding
} StageDiskManager;
static_assert(sizeof(StageDiskManager) == 16);

extern StageRun gStageRun;

// 今のステージのカメラ (gStageRun.vm.camera) を指す
#define CAM (&gStageRun.vm.camera)

extern StageDiskManager gStageDiskManager;  // 0x0203DC50
extern const ScriptCmd* const* const gStageScriptList[STAGE_COUNT];

typedef s16 (*StageRunFunc)(StageRun*);  // s16 を返す根拠は 0x0801bac8

void StageRun_Init(u8 stageID);
void StageRun_Load(u8 stageID, u8 checkPoint);
void StageRun_Clear(struct Renderer* r);
bool32 StageRun_Update(bool8 paused);
void StageRun_Render(bool8 paused);
void StageRun_End(void);
void StageRun_SetCheckpoint(u8 cp);
void StageRun_SetResultCheckpoint(u8 cp);
void StageRun_ApplyGiantElf(StageRun* p);

// --------------------------------------------

s16 Stage0_MissionUpdate(StageRun* p);

// --------------------------------------------

#endif  // __INCLUDE_STAGERUN_H__
