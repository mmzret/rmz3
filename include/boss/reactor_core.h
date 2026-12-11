#ifndef __INCLUDE_BOSS_REACTOR_CORE_H__
#define __INCLUDE_BOSS_REACTOR_CORE_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

// エネルギー再生施設の炉心(スイッチ押し込み部屋)
typedef struct ReactorCore {
  HITBOX_ENTITY_HDR;   // 0x00
  u8 switchHp[6];      // 0xB4, 周りを回る 6 つのボタン (ReactorCoreSwitch) の残り, 7 から叩かれるたびに 1 減り, ロッドで叩くと一度で 0 になる
  u8 unk_ba[2];        // 0xBA
  s32 crossbyneTimer;  // 0xBC, 2 部屋目でクロスバインを呼ぶまでのフレーム数
  u8 unk_c0[36];       // 0xC0
} ReactorCore;
static_assert(sizeof(ReactorCore) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_REACTOR_CORE_H__
