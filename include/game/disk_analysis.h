#ifndef __INCLUDE_GAME_DISK_ANALYSIS_H__
#define __INCLUDE_GAME_DISK_ANALYSIS_H__

#include "gba/gba.h"
#include "types.h"

// ディスク解析画面 (Scene_DiskAnalysis) の状態, GameState.scene を MenuState などと共有する
struct SquareCursorWidget;

#define DEX_STATE(gamestate) (&(gamestate)->scene.dex)

typedef struct DiskDexState {
  u8 unk_00[4];                       // 0x00
  struct SquareCursorWidget* cursor;  // 0x04, 選んでいるディスクを囲むカーソル
  u8 unk_08[2];                       // 0x08
  DiskIDu8 selected;                  // 0x0A, 一覧で選んでいるディスク (0..179)
  u8 topRow;                          // 0x0B, ディスク一覧で一番上に見えている行, 1 行 5 枚で 36 行のうち 6 行ずつ見えるので 0..30
  bool8 redrawList;                   // 0x0C, 立てると一覧を描き直す (表示している行が変わったときなど)
  bool8 exiting;                      // 0x0D, DiskAnalysis_Exit が立てる, 立つとモーダル枠 (DiskModalBorder) が消える
  u8 modalHalfWidth;                  // 0x0E, モーダル枠の横幅の半分, 枠の角は中心 (64, 80) からこの分だけ離れる
  u8 modalHalfHeight;                 // 0x0F, モーダル枠の縦幅の半分
  u8 backdrop[3];                     // 0x10, ディスクを開いている間の背景色 (R, G, B の 5bit), エルフのディスクだけエルフの種類ごとの色
  u8 unk_13[237];                     // 0x13
} DiskDexState;
static_assert(sizeof(DiskDexState) == 256);

struct GameState;
void Scene_DiskAnalysis(struct GameState* g);
u16 SecretDisk_Open(struct GameState* g, DiskIDu8 id, bool8 isResult);
void SecretDisk_ClearAll(void* flagbits);
void SecretDisk_ClearAllHard(void* flagbits);
void SecretDisk_UnlockAll(void* flagbits);
void SecretDisk_GetInStageRun(DiskIDu8 id);
bool8 SecretDisk_AllFound(void);

#endif  // __INCLUDE_GAME_DISK_ANALYSIS_H__
