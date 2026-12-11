#ifndef __INCLUDE_STAGE_GIANT_ELEVATOR_H__
#define __INCLUDE_STAGE_GIANT_ELEVATOR_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct GiantElevatorState {
  u8 activePanims;   // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 unk_001[3];     // 0x001
  u16 unk_004;       // 0x004
  u16 unk_006;       // 0x006
  s32 nearSpeed;     // 0x008, 縦穴の手前の背景が流れる速さ, l->unk_10 の 6 倍に近づく
  Coords32 nearPos;  // 0x00C, 縦穴の手前の背景の位置 (Layer5Draw が BG2 に出す)
  s32 nearShiftX;    // 0x014, 最後に手前の背景が曲がりながら横へずれていく量, PIXEL(480) で止まる
  s32 midSpeed;      // 0x018, 縦穴の中ほどの背景が流れる速さ, l->unk_10 の 4 倍に近づく
  Coords32 midPos;   // 0x01C, 縦穴の中ほどの背景の位置 (Layer5Draw が BG2 に出す)
  s32 farSpeed;      // 0x024, 縦穴の奥の背景が流れる速さ, l->unk_10 の 3 倍に近づく
  Coords32 farPos;   // 0x028, 縦穴の奥の背景の位置 (Layer6Draw が出す)
  u8 unk_030[216];   // 0x030
} GiantElevatorState;
static_assert(sizeof(GiantElevatorState) == 264);

// --------------------------------------------

struct StageRun;

s16 GiantElevator_MissionUpdate(struct StageRun* p);
s16 GiantElevator_FreeUpdate(struct StageRun* p);
void GiantElevator_RemoveBreakableWall(void);

#endif  // __INCLUDE_STAGE_GIANT_ELEVATOR_H__
