#ifndef __INCLUDE_WIDGET_ARMOR_ICONS_H__
#define __INCLUDE_WIDGET_ARMOR_ICONS_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "widget.h"

// ヘッド、ボディ、フットのチップリスト
typedef struct ArmorIcons {
  ENTITY_HDR;      // 0x00
  ENTITY_SPRITE;   // 0x28
  Widget* parent;  // 0x74
  u8 index;        // 0x78, 項目: スロットの中で何番目の項目か
  u8 itemCount;    // 0x79, スロット: 並べる項目の数 (解禁済みのチップの数)
  u8 unk_7a[10];   // 0x7A
} ArmorIcons;
static_assert(sizeof(ArmorIcons) == sizeof(Widget));

#endif  // __INCLUDE_WIDGET_ARMOR_ICONS_H__
