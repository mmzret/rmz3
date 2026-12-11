#ifndef __INCLUDE_DEFINITION_H__
#define __INCLUDE_DEFINITION_H__

#include "gba/types.h"
#include "types.h"

// bitfield
#define FLAG(gameflags, n) ((gameflags)[(n) >> 3] & (1 << ((n) & 7)))
#define SET_FLAG(gameflags, n) ((gameflags)[(n) >> 3] |= (1 << ((n) & 7)))
#define CLEAR_FLAG(gameflags, n) ((gameflags)[(n) >> 3] &= ~(1 << ((n) & 7)))

#define FLAG32(bitfield32, n) ((bitfield32)[(n) >> 5] & (1 << ((n) & 31)))
#define SET_FLAG32(bitfield32, n) (((bitfield32)[(n) >> 5]) |= (1 << ((n) & 31)))
#define CLEAR_FLAG32(bitfield32, n) (((bitfield32)[(n) >> 5]) &= ~(1 << ((n) & 31)))

struct Coord;

u32 TryDropItem(u32 table, struct Coord* c);

// --------------------------------------------

extern bool8 gIsPlayDamageSE;  // 0x0202F330
extern bool8 gInHitStopFrames;
extern u32 gWhitePaintFlags[256 / 32];  // 被ダメ無敵時の白塗り(ビットフィールド)
extern u32 gLifeRecoverAmount;
extern u32 gSubtankRecoverAmount;
extern u32 gECrystalGainAmount;
extern u8 gInChat;
extern bool8 gIsUsingDoor3D;
extern bool8 gInTransport;
extern u8 gMatrixCount;
extern bool8 gPause;
extern u16 gTimeElfTimer;
extern s32 s32_0202f334;
extern u32* gFieldFramePtr;  // 0x0202F384

#endif  // __INCLUDE_DEFINITION_H__
