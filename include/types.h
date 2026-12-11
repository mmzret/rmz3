#ifndef __INCLUDE_TYPES_H__
#define __INCLUDE_TYPES_H__

#include "gba/defines.h"
#include "gba/types.h"

typedef u16 SoundID;
typedef s16 SoundIDs16;
typedef u32 SoundIDu32;
typedef u16 MsgID;
typedef u8 CyberElfID;    // ELF_* in constants/cyberelf.h
typedef u8 DiskNOu8;      // ディスク番号 (1オリジン), DISK_* in constants/diskno.h
typedef s8 DiskNOs8;      // DiskNOu8 の s8
typedef s16 DiskNOs16;    // DiskNOu8 の s16
typedef u8 DiskIDu8;      // DiskNOu8 の 0オリジン版, (DiskNOu8 - 1)
typedef u8 SpriteID;      // gCharaAnimationsTable と gObjectAnimationsTable の添字, CM* / OM* in constants/sprite.h
typedef u8 MotionIdx;     // そのスプライトのモーション一覧の何番目か
typedef u16 MotionID;     // (SpriteID << 8) | MotionIdx, MOTION(spr, idx) で作る
typedef u8 WeaponIDu8;    // WEAPON_* in constants/miscs.h (0=バスター, 1=セイバー, 2=ロッド, 3=シールド)
typedef u32 PlayerInput;  // PAD_XXX

typedef union {
  u32 u32;
  u16 u16[2];
  u8 u8[4];
} State32;
static_assert(sizeof(State32) == 4);

typedef struct {
  s8_8 x;  // 0x0
  s8_8 y;  // 0x2
} Coords16;
static_assert(sizeof(Coords16) == 4);

// 32bitの座標　
// World では (0, 0) が現在のマップの左上
typedef struct Coord {
  s32 x;  // 0x00
  s32 y;  // 0x04, y が大きくなると、　画面の下の方を指す
} Coords32;
static_assert(sizeof(Coords32) == 8);

// 1 つの軸の範囲, min 以上 max 以下
typedef struct Range {
  s32 min;  // 0x00
  s32 max;  // 0x04
} Range;
static_assert(sizeof(Range) == 8);

// ピクセル単位の座標
typedef struct Coord PixelCoords;

/*
  (x, y )------------(x+w, y  )
  |                           |
  |                           |
  (x,y+h)------------(x+w, y+h)
*/
typedef struct Rect {
  s8_8 x;  // 0x00
  s8_8 y;  // 0x02
  s8_8 w;  // 0x04
  s8_8 h;  // 0x06
} Rect;    // 8 bytes
static_assert(sizeof(Rect) == 8);

typedef void unknown;  // まだ型が不明なときは unknown* で一応 void* と区別しておく

typedef struct Metasprite Metasprite;  // 定義は include/motion.h にある, ポインタだけ使うヘッダから typedef 名で書けるように先にしておく

// Entity の基底型, 定義は include/entity.h と include/player.h にある
// 定義を include しないヘッダからも typedef 名で書けるように, typedef だけ先にここでしておく
typedef struct Entity Entity;
typedef struct HitboxEntity HitboxEntity;
typedef struct Player Player;
typedef struct Weapon Weapon;
typedef struct Boss Boss;
typedef struct Enemy Enemy;
typedef struct Projectile Projectile;
typedef struct VFX VFX;
typedef struct Solid Solid;
typedef struct Pickup Pickup;
typedef struct CyberElf CyberElf;
typedef struct Widget Widget;

typedef struct EntityHeader EntityHeader;  // Entity を入れるプール, 定義は include/entity_pool.h にある

#endif  // __INCLUDE_TYPES_H__
