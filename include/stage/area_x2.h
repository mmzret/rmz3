#ifndef __INCLUDE_STAGE_AREA_X2_H__
#define __INCLUDE_STAGE_AREA_X2_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct AreaX2State {
  u16 activePanims;    // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u16 blendTimer;      // 0x002, 毎フレーム増える, 下位 8 ビットで BG の半透明の濃さを周期的に変える
  u8 layerSignals[2];  // 0x004, レイヤ同士の合図, [0] はレイヤ 4 と 6 の間 (チャンクの差し替えと BG のフェード), [1] はレイヤ 4 からレイヤ 5 へ (スクロールを始める)
  u8 unk_006[2];       // 0x006
  u16 unk_008;         // 0x008
  u8 unk_00a[254];     // 0x00A
} AreaX2State;
static_assert(sizeof(AreaX2State) == 264);

// --------------------------------------------

struct StageRun;

s16 AreaX2_MissionUpdate(struct StageRun* p);
s16 AreaX2_FreeUpdate(struct StageRun* p);

#endif  // __INCLUDE_STAGE_AREA_X2_H__
