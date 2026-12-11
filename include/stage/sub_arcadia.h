#ifndef __INCLUDE_STAGE_SUB_ARCADIA_H__
#define __INCLUDE_STAGE_SUB_ARCADIA_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct SubArcadiaState {
  u8 activePanims;          // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  bool8 cyberspaceEntered;  // 0x001, サイバー空間に入ってチャンク (1, 6) を差し替えると 1 になる, 以後サイバー空間の外では元のチャンクに戻す
  u8 unk_002;               // 0x002
  u8 unk_003;               // 0x003
  u8 unk_004[260];          // 0x004
} SubArcadiaState;
static_assert(sizeof(SubArcadiaState) == 264);

// --------------------------------------------

struct StageRun;

s16 SubArcadia_MissionUpdate(struct StageRun* p);
s16 SubArcadia_FreeUpdate(struct StageRun* p);

#endif  // __INCLUDE_STAGE_SUB_ARCADIA_H__
