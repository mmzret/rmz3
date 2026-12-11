#ifndef __INCLUDE_WORLD_COLLISION_H__
#define __INCLUDE_WORLD_COLLISION_H__

#include "gba/gba.h"

// 地形と Collider に対する当たり判定
s32 Collision_PushOutLeft(s32 x, s32 y);
s32 Collision_PushOutLeftTilesOnly(s32 x, s32 y);
s32 Collision_PushOutRight(s32 x, s32 y);
s32 Collision_PushOutRightTilesOnly(s32 x, s32 y);
s32 Collision_PushOutUp(s32 x, s32 y);
s32 Collision_PushOutUpTilesOnly(s32 x, s32 y);
s32 Collision_PushOutDown(s32 x, s32 y);
s32 Collision_GetConveyorSpeedAt(s32 x, s32 y);
s32 Collision_GetConveyorSpeedAtTilesOnly(s32 x, s32 y);
s32 Collision_PushOutDownTilesOnly(s32 x, s32 y);

s32 Collision_FindCeilingY(s32 x, s32 y);
s32 Collision_FindFloorYTilesOnly(s32 x, s32 y);
s32 Collision_FindFloorY(s32 x, s32 y);
s32 Collision_FindRightWallX(s32 x, s32 y);
s32 Collision_FindLeftWallX(s32 x, s32 y);

#endif  // __INCLUDE_WORLD_COLLISION_H__
