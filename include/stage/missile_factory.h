#ifndef __INCLUDE_STAGE_MISSILE_FACTORY_H__
#define __INCLUDE_STAGE_MISSILE_FACTORY_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct MissileFactoryState {
  u8 activePanims;      // 0x000, 動かしているパレットアニメの組のビット, ビットは map_def.c の enum
  u8 unk_001;           // 0x001
  s8 unk_002;           // 0x002
  u8 unk_003;           // 0x003
  u16 frame;            // 0x004, MissileFactory_Update が毎フレーム数える, 上下する足場 (MissileFactoryPlatform) の周期に使う
  u16 unk_006;          // 0x006
  u8 unk_008;           // 0x008
  u8 unk_009;           // 0x009
  u8 unk_00a;           // 0x00A
  u8 unk_00b;           // 0x00B
  u32 rng;              // 0x00C, レイヤ 5 に流す模様を選ぶ乱数
  Solid* omega;         // 0x010, 最後の場面のオメガ (ACTOR_MISSILE_FACTORY_OMEGA)
  Coords32 omegaCoord;  // 0x014, オメガの位置, オメガがいる間は毎フレーム写す
  u8 unk_01c[236];      // 0x01C
} MissileFactoryState;
static_assert(sizeof(MissileFactoryState) == 264);

// --------------------------------------------

struct StageRun;

s16 MissileFactory_MissionUpdate(struct StageRun* p);
s16 MissileFactory_FreeUpdate(struct StageRun* p);
void MissileFactory_SetOmega(Solid* p);

#endif  // __INCLUDE_STAGE_MISSILE_FACTORY_H__
