#ifndef __INCLUDE_STAGE_REPAIR_FACTORY_H__
#define __INCLUDE_STAGE_REPAIR_FACTORY_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct RepairFactoryState {
  u8 unk_000;
  s8 unk_001;
  u8 unk_002;
  u8 unk_003;
  u8 unk_004[260];
} RepairFactoryState;
static_assert(sizeof(RepairFactoryState) == 264);

// --------------------------------------------

struct StageRun;

s16 RepairFactory_MissionUpdate(struct StageRun* p);
s16 RepairFactory_FreeUpdate(struct StageRun* p);
bool16 RepairFactory_BreakBlock(s32 x, s32 y);

#endif  // __INCLUDE_STAGE_REPAIR_FACTORY_H__
