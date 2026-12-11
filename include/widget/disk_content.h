#ifndef __INCLUDE_WIDGET_DISK_CONTENT_H__
#define __INCLUDE_WIDGET_DISK_CONTENT_H__

#include "gba/gba.h"
#include "types.h"

struct GameState;

Entity* CreateDiskContent(struct GameState* g, DiskIDu8 disk, bool8 isChara, MotionID motion, s32 x, s32 y, u8 palSlot);

#endif  // __INCLUDE_WIDGET_DISK_CONTENT_H__
