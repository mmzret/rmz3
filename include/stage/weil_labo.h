#ifndef __INCLUDE_STAGE_WEIL_LABO_H__
#define __INCLUDE_STAGE_WEIL_LABO_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct WeilLaboState {
  u8 activePanims;                  // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 unk_001[3];                    // 0x001
  u32 unk_004;                      // 0x004
  u16 frameCounter;                 // 0x008, Update が毎フレーム数える
  u16 unk_00a;                      // 0x00A
  Boss* omega1g;                    // 0x00C, オメガ第1形態 (Omega1g)
  Coords32 omega1gCoord;            // 0x010, オメガ第1形態の位置, オメガがいる間は毎フレーム写す
  Boss* omegaZX;                    // 0x018, オメガ第2形態 (OmegaZX)
  const Coords32* omegaZXCoordPtr;  // 0x01C, オメガ第2形態の pos を指す
  const Coords32* omegaZXLagPtr;    // 0x020, オメガ第2形態の d を指す, pos を y だけ遅れて追う位置
  Coords32 omegaZXCoord;            // 0x024, *omegaZXCoordPtr の写し
  Coords32 omegaZXLag;              // 0x02C, *omegaZXLagPtr の写し
  u8 unk_034[212];                  // 0x034
} WeilLaboState;
static_assert(sizeof(WeilLaboState) == 264);

// --------------------------------------------

struct StageRun;

s16 WeilLabo_MissionUpdate(struct StageRun* p);
void WeilLabo_SetOmega1g(Boss* p);
void WeilLabo_SetOmegaZX(Boss* p, const Coords32* coord, const Coords32* lag);

#endif  // __INCLUDE_STAGE_WEIL_LABO_H__
