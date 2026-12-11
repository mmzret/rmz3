#ifndef __INCLUDE_ENEMY_BLIZZACK_SUB_H__
#define __INCLUDE_ENEMY_BLIZZACK_SUB_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

// BlizzackSub.work[0], 種類
#define BLIZZACK_SUB_HORN 0        // 頭に重ねる氷の角
#define BLIZZACK_SUB_ICICLE 1      // 壁から伸びる氷柱
#define BLIZZACK_SUB_LOWER_BODY 2  // 真っ二つにされて残る下半身

// ブリザックが出すサブエンティティ, 種類は work[0] (BLIZZACK_SUB_*), work[1] は右向きか
typedef struct BlizzackSub {
  HITBOX_ENTITY_HDR;      // 0x00
  u8 unk_b4[8];           // 0xB4
  MotionID spriteAnimID;  // 0xBC
  u8 unk_be[6];           // 0xBE
} BlizzackSub;
static_assert(sizeof(BlizzackSub) == sizeof(Enemy));

BlizzackSub* CreateBlizzackSub(Entity* e, u8 kind, bool8 xflip);

#endif  // __INCLUDE_ENEMY_BLIZZACK_SUB_H__
