#ifndef __INCLUDE_STAGE_OLD_RESIDENTIAL_H__
#define __INCLUDE_STAGE_OLD_RESIDENTIAL_H__

#include "gba/gba.h"
#include "tile.h"
#include "types.h"

// 0x0202F228
typedef struct OldResidentialState {
  Solid* leaf;          // 0x000
  bool8 foliageBurned;  // 0x004, 炎 (BurningFlame) が葉やツタのタイルを消すと 1 になり, Layer2Draw がそのレイヤを描き直す
  u8 unk_005[3];        // 0x005
  u16 mushroom1Timer;   // 0x008, ANIM_MUSHROOM1 のタイマー, 132 で 0 に戻る
  u16 mushroom1Step;    // 0x00A, sMushroomFrames の今の添字
  u16 mushroom23Timer;  // 0x00C, ANIM_MUSHROOM2 と ANIM_MUSHROOM3 のタイマー
  u16 unk_00e;          // 0x00E
  u16 woodTimer;        // 0x010, ANIM_WOOD56 のタイマー, 183 で 0 に戻る
  u16 woodStep;         // 0x012, sWoodFrames の今の添字
  u8 unk_014[244];      // 0x014
} OldResidentialState;
static_assert(sizeof(OldResidentialState) == 264);

// --------------------------------------------

struct StageRun;

s16 OldResidential_MissionUpdate(struct StageRun* p);
s16 OldResidential_FreeUpdate(struct StageRun* p);
TileAttr OldResidential_GetTileAt(s32 x, s32 y);
void OldResidential_ClearTile(s32 x, s32 y);
void OldResidential_RemoveCrumblingRock(Coords32* c);
void FUN_0800e370(Coords32* c);

#endif  // __INCLUDE_STAGE_OLD_RESIDENTIAL_H__
