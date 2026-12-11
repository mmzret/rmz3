#ifndef __INCLUDE_STAGE_RESISTANCE_BASE_H__
#define __INCLUDE_STAGE_RESISTANCE_BASE_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct ResistanceBaseState {
  u8 activePanims;  // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 weather;       // 0x001, 天気 (ResistanceBaseWeather)
  u8 snowTimer;     // 0x002, 雪の日に数え, 雪を降らせる間隔に使う
  u8 unk_003;       // 0x003
  u8 unk_004[260];  // 0x004
} ResistanceBaseState;
static_assert(sizeof(ResistanceBaseState) == 264);

// --------------------------------------------

struct StageRun;

s16 ResistanceBase_StageRunUpdate(struct StageRun* p);

#endif  // __INCLUDE_STAGE_RESISTANCE_BASE_H__
