#ifndef __INCLUDE_ENEMY_LEMMINGLES_NEST_H__
#define __INCLUDE_ENEMY_LEMMINGLES_NEST_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct LemminglesNest {
  HITBOX_ENTITY_HDR;  // 0x00
  u32 children;       // 0xB4, 子のレミングルス (work[1] が 0..3) ごとのビット, NEST_ALIVE など
  u8 unk_b8[12];      // 0xB8
} LemminglesNest;
static_assert(sizeof(LemminglesNest) == sizeof(Enemy));

// LemminglesNest.children
#define NEST_ALIVE(n) (1 << (n))           // n 番目の子が生きている
#define NEST_RETURNED(n) (1 << ((n) + 4))  // n 番目の子が巣に戻ってきた
#define NEST_B8(n) (1 << ((n) + 8))        // 戻ってきたときに子が立てる, 次に出すときの出し方が変わる

#endif  // __INCLUDE_ENEMY_LEMMINGLES_NEST_H__
