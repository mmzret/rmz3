#ifndef __INCLUDE_STAGE_SPACECRAFT_H__
#define __INCLUDE_STAGE_SPACECRAFT_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct SpacecraftState {
  Boss* omega;          // 0x000, オメガ (Omega1w)
  Coords32 omegaCoord;  // 0x004, オメガの位置, オメガがいる間は毎フレーム写す
  u8 unk_00c[2];        // 0x00C
  u16 activePanims;     // 0x00E, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 unk_010[248];      // 0x010
} SpacecraftState;
static_assert(sizeof(SpacecraftState) == 264);

// --------------------------------------------

struct StageRun;

s16 Spacecraft_MissionUpdate(struct StageRun* p);
s16 Spacecraft_FreeUpdate(struct StageRun* p);
void Spacecraft_SetOmega(Boss* p);
bool16 FUN_0800bd38(s32 x, s32 y);
void FUN_0800bd78(s32 x, s32 y);
void FUN_0800bdd4(s32 x, s32 y);

#endif  // __INCLUDE_STAGE_SPACECRAFT_H__
