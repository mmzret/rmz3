#ifndef __INCLUDE_STAGE_ENERGY_FACILITY_H__
#define __INCLUDE_STAGE_ENERGY_FACILITY_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct EnergyFacilityState {
  u8 activePanims;     // 0x00, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 unk_001[3];       // 0x01
  s32 hookRailPos[2];  // 0x04, 鉄骨のフックが流れる2本のレール上の位置 (ピクセル), [0] と [1] は逆向きに流れる
  u8 crystalTimer;     // 0x0C, ボス部屋のクリスタルのアニメのタイマー, 0..26
  u8 wallTimer;        // 0x0D, エリア 5 の明かりを点けてからの壁の模様のアニメのタイマー, 90 で止まる
  u16 unk_00e;         // 0x0E, エリア 2 の明かりが点いている間に回る 576 フレーム周期のタイマー
  u8 meterTimer;       // 0x10, 電力量計のアニメのタイマー, 0..31
  u8 liquidTimer;      // 0x11, 前半の液体のアニメのタイマー, 0..23
  u8 fanSpeed;         // 0x12, ファンの回る速さ, 明かりを点けると 64 まで上がる
  u8 unk_013;          // 0x13, unk_016 を進める速さ, 明かりを点けると 64 まで上がる
  u16 fanPhase;        // 0x14, ファンの回転の進み, fanSpeed ずつ増えて 768 で戻る
  u16 unk_016;         // 0x16
  u8 unk_018[240];     // 0x18
} EnergyFacilityState;
static_assert(sizeof(EnergyFacilityState) == 264);

// --------------------------------------------

struct StageRun;

s16 EnergyFacility_MissionUpdate(struct StageRun* p);
s16 EnergyFacility_FreeUpdate(struct StageRun* p);
Coords32* EnergyFacility_GetAreaTarget(Coords32* c);

#endif  // __INCLUDE_STAGE_ENERGY_FACILITY_H__
