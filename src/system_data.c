#include "system_data.h"

#include "game/minigame.h"
#include "gba/gba.h"
#include "global.h"
#include "mod.h"
#include "sram.h"

/**
 * Manages the saving of system data.
 * Specifically, it manages high scores for mini-games, unlocking Hard Mode and Ultimate Mode, and usage flags for The Modification Cards.
 */

SystemSaveData gSystemSaveData;  // 0x020021B0

static const u8 sMsgBoxModIDs[8] = {MOD_20, MOD_21, MOD_23, MOD_42, MOD_56, MOD_64, MOD_81, MOD_83};  // 0x08338DC4
static const u8 sTitleScreenModIDs[4] = {MOD_0, MOD_58, MOD_96, MOD_98};
static const u8 sElevatorModIDs[2] = {MOD_09, MOD_51};
static const u8 sWeatherModIDs[2] = {MOD_77, MOD_28};
static const u8 sCielComputerModIDs[4] = {MOD_32, MOD_40, MOD_57, MOD_78};
static const u8 sLifeEnergyModIDs[2] = {MOD_22, MOD_94};
static const u8 sECrystalModIDs[2] = {MOD_29, MOD_61};
static const u8 sDiskModIDs[2] = {MOD_49, MOD_79};
static const u8 sExtraLifeModIDs[2] = {MOD_16, MOD_70};
static const u8 sBulletModIDs[2] = {MOD_15, MOD_53};
static const u8 sAllResetModIDs[4] = {MOD_26, MOD_39, MOD_66, MOD_69};

/**
 * @note 0x080082E4
 */
void SystemData_Load(void) {
  s8 health = -1;
  if (Sram_ValidateSector(SECTOR_SYSTEM, sizeof(gSystemSaveData))) {
    s8 tmp;
    Sram_StartRead(SECTOR_SYSTEM, &gSystemSaveData, sizeof(gSystemSaveData));
    do {
      Sram_Update();
      if (gSramState.mode != 1) {
        tmp = gSramState.readResult;
      } else {
        tmp = 0;
      }
      health = tmp;
    } while (tmp == 0);
  }

  if (health < 0) {
    MemFill32(0, &gSystemSaveData, sizeof(gSystemSaveData));
    gSystemSaveData.mmbn4 = 0x32DA;
    SystemData_Save();
  }
}

/**
 * @note 0x08008368
 */
void SystemData_Save(void) {
  Sram_StartWrite(SECTOR_SYSTEM, &gSystemSaveData, sizeof(gSystemSaveData));
  do {
    do {
      Sram_Update();
    } while (gSramState.mode == 2);
  } while (gSramState.writeResult == 0);
}

/**
 * @brief "改造カード"の効果 id の有効と無効を切り替える, 見た目を変える効果を有効にすると同じ種類のほかの効果は無効になり, リセットの効果はすべてを無効にする
 * @param id 改造カードの効果の番号 (1..MOD_COUNT, カードに書かれた番号とは別), 効果のフラグは SystemSaveData.flags の MOD_FLAG_START + id - 1 ビット目
 *           例: id = 1 は MOD_0, id = 13 は MOD_DAMAGE_50P, id = 78 は MOD_FLYING_FISH
 */
void SystemData_ToggleMod(u8 id) {
  s16 i;
  u8 mod = MOD_FLAG_START + id - 1;

#define SELECT_LOOK(ids, n, look)                    \
  for (i = 0; i < (n); i++) {                        \
    if (mod == ids[i]) {                             \
      if (FLAG(gSystemSaveData.flags, mod)) {        \
        gSystemSaveData.look = 0;                    \
      } else {                                       \
        gSystemSaveData.look = i + 1;                \
        for (i = 0; i < (n); i++) {                  \
          CLEAR_FLAG(gSystemSaveData.flags, ids[i]); \
        }                                            \
      }                                              \
      break;                                         \
    }                                                \
  }

  SELECT_LOOK(sMsgBoxModIDs, 8, messageWindow);
  SELECT_LOOK(sTitleScreenModIDs, 4, titleScreen);
  SELECT_LOOK(sElevatorModIDs, 2, elevator);
  SELECT_LOOK(sWeatherModIDs, 2, weather);
  SELECT_LOOK(sCielComputerModIDs, 4, cielComputer);
  SELECT_LOOK(sLifeEnergyModIDs, 2, lifeEnergy);
  SELECT_LOOK(sECrystalModIDs, 2, crystal);
  SELECT_LOOK(sDiskModIDs, 2, disk);
  SELECT_LOOK(sExtraLifeModIDs, 2, zPanel);
  SELECT_LOOK(sBulletModIDs, 2, bullet);
#undef SELECT_LOOK

  for (i = 0; i < 4; i++) {
    if (mod == sAllResetModIDs[i]) {
      for (i = MOD_FLAG_START; i < MOD_FLAG_START + MOD_COUNT; i++) {
        CLEAR_FLAG(gSystemSaveData.flags, i);
      }
      gSystemSaveData.messageWindow = gSystemSaveData.titleScreen = gSystemSaveData.elevator = gSystemSaveData.weather = gSystemSaveData.cielComputer = gSystemSaveData.lifeEnergy = gSystemSaveData.crystal = gSystemSaveData.disk = gSystemSaveData.zPanel = gSystemSaveData.bullet =
          0;
      SystemData_Save();
      return;
    }
  }

  if (FLAG(gSystemSaveData.flags, mod)) {
    CLEAR_FLAG(gSystemSaveData.flags, mod);
    SystemData_Save();
  } else {
    SET_FLAG(gSystemSaveData.flags, mod);
    SystemData_Save();
  }
}

/**
 * @brief ミニゲームが1つでも遊べるなら1が返る
 * @note 0x080089E4
 */
bool16 SystemData_IsAnyMinigameUnlocked(void) {
  bool8 ok = FALSE;
  if (gSystemSaveData.keys[2 + MINIGAME_ZERO] == (gSineTable[10 + MINIGAME_ZERO] & 0xFF)) {
    ok = TRUE;
  } else if (gSystemSaveData.keys[2 + MINIGAME_CIEL] == (gSineTable[10 + MINIGAME_CIEL] & 0xFF)) {
    ok = TRUE;
  } else if (gSystemSaveData.keys[2 + MINIGAME_COPY_X] == (gSineTable[10 + MINIGAME_COPY_X] & 0xFF)) {
    ok = TRUE;
  } else if (gSystemSaveData.keys[2 + MINIGAME_HARPUIA] == (gSineTable[10 + MINIGAME_HARPUIA] & 0xFF)) {
    ok = TRUE;
  } else if (gSystemSaveData.keys[2 + MINIGAME_FEFNIR] == (gSineTable[10 + MINIGAME_FEFNIR] & 0xFF)) {
    ok = TRUE;
  } else if (gSystemSaveData.keys[2 + MINIGAME_LEVIATHAN] == (gSineTable[10 + MINIGAME_LEVIATHAN] & 0xFF)) {
    ok = TRUE;
  } else if (gSystemSaveData.keys[2 + MINIGAME_PHANTOM] == (gSineTable[10 + MINIGAME_PHANTOM] & 0xFF)) {
    ok = TRUE;
  }
  return ok;
}
