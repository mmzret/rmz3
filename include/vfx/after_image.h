#ifndef __INCLUDE_VFX_AFTER_IMAGE_H__
#define __INCLUDE_VFX_AFTER_IMAGE_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

typedef struct AfterImage {
  ENTITY_HDR;        // 0x00
  ENTITY_SPRITE;     // 0x28
  Coords32 drawPos;  // 0x74, 実際に描く位置 (spr.c が指す), 前の残像を pos, d, unk_coord に 3 フレーム分ためて遅らせる
  u8 unk_7c[8];      // 0x7C
} AfterImage;
static_assert(sizeof(AfterImage) == sizeof(VFX));

Entity* CreateAfterImages(Entity* p);

#endif  // __INCLUDE_VFX_AFTER_IMAGE_H__
