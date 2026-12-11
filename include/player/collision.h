#ifndef __INCLUDE_PLAYER_COLLISION_H__
#define __INCLUDE_PLAYER_COLLISION_H__

// プレイヤーと地形, Collider の当たり判定と押し出し

#include "tile.h"
#include "types.h"

// すり抜け床か (上からだけ乗れて, 形が空でもはしごでもない)
#define IS_SOFT_PLATFORM(attr) (((attr) & TATTR_SOFT_PLATFORM) && ((attr) & 0xF) && (((attr) & 0xF) <= 0xE))

bool8 Player_PushOutOfQuicksand(Player* z, const Rect* p);
TileAttr Player_PushOutOfFloor(Player* z, const Rect* p, bool8 inAir);
TileAttr Player_PushOutOfCeiling(Player* z, const Rect* p, bool8 _);
TileAttr Player_CheckCeilingOnLadder(Player* z, const Rect* p, bool8 _);
TileAttr Player_GetAttrAtCenter(Player* z, const Rect* r1, bool8 _);
u8 Player_TryContinueLadderUp(Player* z, const Rect* range, bool8 _);
u8 Player_TryLadderDown(Player* z, const Rect* p, bool8 _);
u8 Player_TryLadderUp(Player* z, const Rect* p, bool8 r2);
TileAttr Player_IsOnSoftPlatform(Player* z, const Rect* p, bool8 _);
TileAttr Player_PushOutOfWall(Player* z, const Rect* p, bool8 backSide);
u8 Player_TryContinueLadderDown(Player* z, const Rect* p, bool8 r2);
bool8 Player_ClampToBounds(Player* z, const Rect* p, bool8 r2);
bool8 Player_CanWallSlide(Player* z, const Rect* p, bool8 _);
bool8 Player_IsForwardPressed(Player* z, const Rect* p, bool8 _);
bool8 Player_IsAgainstWall(Player* z, const Rect* p, bool8 _);
u8 Player_MoveWithColliders(Player* z, const Rect* range);
u8 Player_ApplyTerrainEffects(Player* z, const Rect* range);
TileAttr Player_GetFloorAttr(Player* z, const Rect* p, bool8 centerOnly);
TileAttr Player_PushOutOfColliderY(Player* z, s32 x, s32 y, Coords32* c);
void Player_CollectNearbyColliders(Player* z);
void Player_SetBounds(Player* z, s32 left, s32 top, s32 right, s32 bottom);
u8 Player_CheckWallJump(Player* z, const Rect* range, bool8 _);
bool8 Player_CanGroundDash(Player* z, const Rect* range);

#endif  // __INCLUDE_PLAYER_COLLISION_H__
