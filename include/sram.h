#ifndef __INCLUDE_SRAM_H__
#define __INCLUDE_SRAM_H__

#include "gba/gba.h"
#include "types.h"

#define SRAM_SIZE (32 * 1024)

// 2730 * 12 = 32760
#define SECTOR_SIZE 2730

#define GAME_SECTOR_NUM 5                  // ゲームのセーブスロット
#define SECTOR_NUM (GAME_SECTOR_NUM + 1)   // ゲームのセーブスロット5つ + システムデータ用のセーブスロット1つ
#define TOTAL_SECTOR_NUM (SECTOR_NUM * 2)  // メインのセーブデータとバックアップのセーブデータを合わせた数

enum SectorID {
  SECTOR_GAME_0,  // ゲームのセーブスロット1
  SECTOR_GAME_1,  // ゲームのセーブスロット2
  SECTOR_GAME_2,  // ゲームのセーブスロット3
  SECTOR_GAME_3,  // ゲームのセーブスロット4
  SECTOR_GAME_4,  // ゲームのセーブスロット5
  SECTOR_SYSTEM,  // システムデータ用のセクタ (ゲームのプレイヤーからは見れない)
};

// 各セクタのヘッダ
typedef struct {
  u32 magic;     // 0x00, "INTI", これでない場合はセーブデータが無いと判断する
  u32 checksum;  // 0x04, データ部分のバイトの和, 読み込み後にデータを引いて 0 になれば壊れていない
  u32 size;      // 0x08, セクタのデータ部分のサイズ(つまり、 sector0..4: sizeof(GameSaveData), sector5: sizeof(SystemSaveData))
  u8 unk_c;      // 0x0C, 11 で固定
  u8 unk_d;      // 0x0D, Sram_WriteStep が 6 を書く
  u8 sector;     // 0x0E, セクタ
  u8 unk_f;      // 0x0F, Sram_WriteStep が 1 を書く
} SectorHeader;  // 16 bytes
static_assert(sizeof(SectorHeader) == 16);

// SramState.busStatus, Sram_WriteStep と Sram_ReadStep が 1 回の呼び出しで進める段階
enum SramBusStatus {
  SRAM_BUS_START = 0,   // 再試行の回数を戻し, メインのセクタから始める
  SRAM_BUS_HEADER = 1,  // セクタのヘッダを読み書きする
  SRAM_BUS_DATA = 2,    // データを SRAM_BATCH_SIZE バイトずつ読み書きする
  SRAM_BUS_END = 3,     // 終わり, バックアップのセクタがまだならそちらでもう一度行う
};

#define SRAM_BATCH_SIZE 2080  // 1 フレームに読み書きするバイト数

typedef struct SramState {
  u8 mode;          // 0x00, 0: 何もしていない, 1: 読み込み中, 2: 書き込み中
  u8 sector;        // 0x01
  u8 step;          // 0x02, sSramRoutine の添字, 0: 何もしない, 1: 書き込み, 2: 読み込み
  u8 busStatus;     // 0x03, enum SramBusStatus
  s16 retryCount;   // 0x04
  u16 useBackup;    // 0x06, 0 ならメインのセクタ, 1 ならバックアップのセクタ (6 セクタ後ろ) を読み書きしている
  u8* start;        // 0x08, 例: 0x02036dbc ここからメインのセーブデータ
  u8* wramAddr;     // 0x0C, start から始まって処理と共に増える
  u8* sramAddr;     // 0x10, セーブデータのある場所
  s32 length;       // 0x14, データ部分のサイズ
  u32 remaining;    // 0x18, length から始まってセーブが進むにつれて減っていく
  s16 writeResult;  // 0x1C, Sram_StartWrite が 0 にし, 書き込みが終わると 0 以外になる
  s16 readResult;   // 0x1E, Sram_StartRead が 0 にし, 読み込みが終わると 0 以外になる, 負の値なら壊れている
} SramState;        // 32 bytes
static_assert(sizeof(SramState) == 32);

extern SramState gSramState;

void Sram_Update(void);
bool32 Sram_ValidateSector(u8 sector, s32 length);
s32 Sram_DeleteSector(u8 sector);
s32 Sram_StartWrite(u8 sector, void* data, u32 bytesize);
s32 Sram_StartRead(u8 sector, void* data, u32 bytesize);

void nop_080033d4(SramState*);
void Sram_WriteStep(SramState*);
void Sram_ReadStep(SramState*);

// --------------------------------------------

// セクタ および SRAM のレイアウト

typedef struct PACKED {
  SectorHeader h;                        // 0x0
  u8 data[592];                          // 0x10, 592 = sizeof(GameSaveData);
  u8 padding[SECTOR_SIZE - (16 + 592)];  // 0x260
} GameSaveSector;
static_assert(sizeof(GameSaveSector) == SECTOR_SIZE);

typedef struct PACKED {
  SectorHeader h;                       // 0x0
  u8 data[80];                          // 0x10, 80 = sizeof(SystemSaveData);
  u8 padding[SECTOR_SIZE - (16 + 80)];  // 0x60
} SystemSaveSector;
static_assert(sizeof(SystemSaveSector) == SECTOR_SIZE);

// これが 0x0E000000 や .sav のレイアウト, あくまでドキュメント用途でこの構造体定義は使わない
typedef struct SRAM {
  GameSaveSector game[GAME_SECTOR_NUM];         // 0x0
  SystemSaveSector system;                      // 0x3552
  GameSaveSector game_backup[GAME_SECTOR_NUM];  // 0x3FFC, .game のバックアップセクタ
  SystemSaveSector system_backup;               // 0x754E, .system のバックアップセクタ
  u8 _[8];                                      // padding
} SRAM;
static_assert(sizeof(SRAM) == SRAM_SIZE);

#endif  // __INCLUDE_SRAM_H__
