#ifndef __INCLUDE_STAGE_OCEAN_H__
#define __INCLUDE_STAGE_OCEAN_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct OceanState {
  u8 activePanims;   // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 aquariumTimer;  // 0x001, 後半の背景の水槽のアニメの時間, 0..63
  s8 pumpTimer;      // 0x002, 中ボス部屋のプロペラのアニメの時間, 0..8
  u8 unk_003;        // 0x003
  Solid* btns[4];    // 0x004, 踏むと水位が 1 段下がる排水スイッチ (SeaLevelButton)
  u8 unk_014[244];   // 0x014
} OceanState;
static_assert(sizeof(OceanState) == 264);

// --------------------------------------------

struct StageRun;

s16 Ocean_MissionUpdate(struct StageRun* p);
s16 Ocean_FreeUpdate(struct StageRun* p);
void Ocean_RemoveBreakableWall(Coords32* c);
bool16 Ocean_BreakBlock(s32 x, s32 y);

#endif  // __INCLUDE_STAGE_OCEAN_H__
