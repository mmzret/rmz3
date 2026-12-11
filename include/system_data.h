#ifndef __INCLUDE_SYSTEM_DATA_H__
#define __INCLUDE_SYSTEM_DATA_H__

#include "gba/gba.h"
#include "sram.h"
#include "types.h"

/**
 * @note ミニゲームなどのシステム全体で共有するデータ
 * @note SECTOR_SYSTEM には SectorHeader + SystemSaveData が保存される
 * @note 0x020021B0
 */
typedef struct SystemSaveData {
  u8 flags[24];  // 0x00, bit0..62: カットシーン視聴済みフラグ("cutscene.h"), bit63..: 改造カード("mod.h")
  u8 keys[9];    // 0x18, 解禁のキー, [0] ハードモード, [1] アルティメットモード, [2 + n] ミニゲーム n, 解禁すると gSineTable[8 + i] の下位バイトが入る, 0 なら未解禁
  u8 pad_21[3];
  u32 minigameHiscores[7];  // 0x24
  u32 mmbn4;                // 0x40, 0x020021f0, ロックマンエグゼ4との通信で変化
  u8 messageWindow;         // 0x44, Msgbox border design, 0: Default, 1: bold, 2: blue, 3: Scream, 4: Mechanical, 5: Plant, 6: Windows, 7: ?: 8: Scream Yellow
  u8 titleScreen;           // 0x45, 0: Default, 1..3: Zero, 4: Ciel
  u8 elevator;              // 0x46, 0: Default, 1: Wood, 2: MMX
  u8 weather;               // 0x47, 0: Default, 1: Night, 2: Snowy
  u8 cielComputer;          // 0x48, 0: Default, 1: White, 2: like Vending Machine, 3: ?, 4: ?
  u8 lifeEnergy;            // 0x49, 0: Default, 1: Blue Orbs, 2: Flashing Square
  u8 crystal;               // 0x4A, 0: Default, 1: Orbs, 2: Green
  u8 disk;                  // 0x4B, 0: Default, 1: Blue, 2: Red
  u8 zPanel;                // 0x4C, Z パネル (1UP) の見た目, 0: Default, 1: Blue, 2: Green
  u8 bullet;                // 0x4D, 0: Default, 1: Black, 2: Realistic
  u16 _;
} SystemSaveData;  // 80 bytes
static_assert(sizeof(SystemSaveData) == 80);

// エグゼ4 から受け取ったデータが保存されているか (0x32DA は保存されていないときの値)
#define IS_MMBN4_DATA_SAVED() ((gSystemSaveData.mmbn4 != 0x32DA) && (gSystemSaveData.mmbn4 != 0))

extern SystemSaveData gSystemSaveData;
void SystemData_Load(void);
void SystemData_Save(void);
void SystemData_ToggleMod(u8 id);
bool16 SystemData_IsAnyMinigameUnlocked(void);

#endif  // __INCLUDE_SYSTEM_DATA_H__
