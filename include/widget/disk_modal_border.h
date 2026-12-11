#ifndef __INCLUDE_WIDGET_DISK_MODAL_BORDER_H__
#define __INCLUDE_WIDGET_DISK_MODAL_BORDER_H__

#include "gba/gba.h"
#include "types.h"

struct GameState;

// モーダル枠のどの角か (work[0]), bit0 が立つと右, bit1 が立つと下で, 左上の角の絵を反転して使う
enum DiskModalBorderCorner {
  DISK_MODAL_BORDER_TOP_LEFT = 0,
  DISK_MODAL_BORDER_TOP_RIGHT = 1,
  DISK_MODAL_BORDER_BOTTOM_LEFT = 2,
  DISK_MODAL_BORDER_BOTTOM_RIGHT = 3,
};

Widget* CreateDiskModalBorder(struct GameState* g, u8 corner);

#endif  // __INCLUDE_WIDGET_DISK_MODAL_BORDER_H__
