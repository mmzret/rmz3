#ifndef __INCLUDE_ENEMY_MEGAMILPA_NODE_H__
#define __INCLUDE_ENEMY_MEGAMILPA_NODE_H__

#include "boss/megamilpa.h"
#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct {
  HITBOX_ENTITY_HDR;  // 0x00
  Megamilpa* parent;  // 0xB4
  u8 nodeIdx;         // 0xB8
  u8 shotCount;       // 0xB9, 弾を撃つ間隔を数える
  s16 delay;          // 0xBA, 動き出すまでの待ち時間, nodeIdx ごとにずらす
  u8 unk_bc[8];       // 0xBC
} MegamilpaNode;
static_assert(sizeof(MegamilpaNode) == sizeof(Enemy));

MegamilpaNode* CreateMegamilpaNode(u8 idx);

#endif  // __INCLUDE_ENEMY_MEGAMILPA_NODE_H__
