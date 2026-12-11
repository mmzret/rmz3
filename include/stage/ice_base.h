#ifndef __INCLUDE_STAGE_ICE_BASE_H__
#define __INCLUDE_STAGE_ICE_BASE_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct IceBaseState {
  u16 activePanims;  // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 unk_002[262];   // 0x002
} IceBaseState;
static_assert(sizeof(IceBaseState) == 264);

// --------------------------------------------

struct StageRun;

s16 IceBase_MissionUpdate(struct StageRun* p);
s16 IceBase_FreeUpdate(struct StageRun* p);

#endif  // __INCLUDE_STAGE_ICE_BASE_H__
