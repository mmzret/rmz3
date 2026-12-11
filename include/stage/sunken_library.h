#ifndef __INCLUDE_STAGE_SUNKEN_LIBRARY_H__
#define __INCLUDE_STAGE_SUNKEN_LIBRARY_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct SunkenLibraryState {
  u8 activePanims;  // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 leakageTimer;  // 0x001, 切れた電線の漏電が今の火花 (または休み) を続ける残りフレーム
  u8 leakageSpark;  // 0x002, 漏電で出している火花の種類 (1, 2), 0 は休み
  u8 unk_003;       // 0x003
  u32 rng;          // 0x004
  u16 unk_008;      // 0x008
  u16 theta;        // 0x00A, 水位を上下させる sin の角度 (2 フレームで 1 進む)
  u16 unk_00c;      // 0x00C
  u8 unk_00e[250];  // 0x00E
} SunkenLibraryState;
static_assert(sizeof(SunkenLibraryState) == 264);

// StageRun.stage の水没した図書館での使い方
typedef struct SunkenLibraryRunState {
  Coords32 doorReturnCoord;  // 0x00, 3D ドアの戻り先
  u32 rng;                   // 0x08, データのある部屋を決める乱数の種
  u8 diskRoomIdxs[24];       // 0x0C, 部屋の並び, [0..7] は内側の 8 部屋, [8..23] は外周の 16 部屋をそれぞれ並べ替えたもので, [0..3] がデータのある部屋
} SunkenLibraryRunState;     // 36 bytes
static_assert(sizeof(SunkenLibraryRunState) == 36);

// --------------------------------------------

struct StageRun;

s16 SunkenLibrary_MissionUpdate(struct StageRun* p);
s16 SunkenLibrary_FreeUpdate(struct StageRun* p);
Coords32* SunkenLibrary_GetRoomCoord(u8 idx);
Coords32* SunkenLibrary_GetDoorDestination(Coords32* c);
Coords32* SunkenLibrary_GetReturnCoord(Coords32* _);

#endif  // __INCLUDE_STAGE_SUNKEN_LIBRARY_H__
