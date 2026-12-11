#ifndef __INCLUDE_BOSS_LOCOMO_IF_H__
#define __INCLUDE_BOSS_LOCOMO_IF_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

struct TopGabyoall;

typedef struct LocomoIF {
  HITBOX_ENTITY_HDR;                 // 0x00
  Entity* elfx;                      // 0xB4, Element FX
  u32 rotation;                      // 0xB8, 回転の角度 (下位 8 ビットは小数)
  bool8 isIce;                       // 0xBC, FALSE なら炎, TRUE なら冷気を吐く, 吐くたびに入れ替わる
  bool8 spinPlatforms;               // 0xBD, 立てると周りの台座 (LocomoIFPlatform) が回りはじめる, 台座が止まると FALSE に戻る
  u8 paletteAnimID;                  // 0xBE, 再生中のパレットアニメーション, 0 なら無し
  u8 unk_bf;                         // 0xBF
  struct TopGabyoall* gabyoalls[3];  // 0xC0, 部屋の床と左右の壁に置くトップガビョール
  u8 unk_cc[24];                     // 0xCC
} LocomoIF;
static_assert(sizeof(LocomoIF) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_LOCOMO_IF_H__
