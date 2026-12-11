#ifndef __INCLUDE_STAGE_VOLCANO_H__
#define __INCLUDE_STAGE_VOLCANO_H__

#include "gba/gba.h"
#include "types.h"

struct Crossbyne;

// 0x0202F228
typedef struct VolcanoState {
  u8 unk_000;
  u8 unk_001;
  u8 unk_002;
  u8 unk_003;
  u16 unk_004;
  u16 unk_006;
  Solid* coffins[2];
  u8 unk_010[248];
} VolcanoState;
static_assert(sizeof(VolcanoState) == 264);

// StageRun.stage の火山での 1 要素, [0] は倒したクロスバインの数, [1..] は出したクロスバイン
typedef union VolcanoRunSlot {
  u16 crossbyneKillCount;       // 0x00, [0] のときだけ
  struct Crossbyne* crossbyne;  // 0x00, [1..] のとき
} VolcanoRunSlot;               // 4 bytes
static_assert(sizeof(VolcanoRunSlot) == 4);

// --------------------------------------------

struct StageRun;

s16 Volcano_MissionUpdate(struct StageRun* p);
s16 Volcano_FreeUpdate(struct StageRun* p);

#endif  // __INCLUDE_STAGE_VOLCANO_H__
