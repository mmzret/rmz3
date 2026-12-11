#ifndef __INCLUDE_BG_H__
#define __INCLUDE_BG_H__

#include "constants/constants.h"
#include "gba/gba.h"

// MapDef.bg, Bg_LoadMap の引数 bg16 などで使われる値
#define USE_BGn(n) ((n << 4) | (1 << n))
#define USE_BG1 USE_BGn(1)  // 0x12
#define USE_BG2 USE_BGn(2)  // 0x24
#define USE_BG3 USE_BGn(3)  // 0x38

#define SHADOW_BGCNT(n) (*(gVideoRegBuffer.bgcnt + (n)))
#define CHAR_BASE(n) ((void*)((SHADOW_BGCNT(n) & 0xC) << 12))
#define SCREEN_BASE(n) ((SHADOW_BGCNT(n) & 0x1F00) << 3)
#define SCREEN_ADDR(bgIdx) ((void*)(BG_VRAM + SCREEN_BASE(bgIdx)))

#define SHADOW_BGHOFS(n) (*(&gVideoRegBuffer.bgofs[0].x + (n) * 2))
#define SHADOW_BGVOFS(n) (*(&gVideoRegBuffer.bgofs[0].y + (n) * 2))
#define SET_SHADOW_BGOFS(n, x, y) (*(u32*)&gVideoRegBuffer.bgofs[n] = ((y) << 16) | (x))

typedef struct BgMapHeader {
  u32 unk_00;   // 0x00
  u16 w;        // 0x04
  u16 h;        // 0x06
} BgMapHeader;  // 8 bytes
static_assert(sizeof(BgMapHeader) == 8);

typedef struct BgOfs {
  u16 x;  // 0x00, ピクセル単位
  u16 y;  // 0x02, ピクセル単位
} BgOfs;  // 4 bytes
static_assert(sizeof(BgOfs) == 4);

// 表示まわりの I/O レジスタに書く値を EWRAM に置いた写し (gVideoRegBuffer), メンバ名とコメントのレジスタ名は写し先の実レジスタのもの, 実レジスタへは Bg_Flush が書き込む
typedef struct WramVideoRegister {
  u16 dispcnt;                  // 0x00, bit13..15 は無視される (gWindowRegBuffer が担う), WramWindowRegister.dispcnt と OR したものが 実際のDISPCNT
  u16 _;                        // 0x02, padding
  u16 bgcnt[4];                 // 0x04, 直接読み書きせずに SHADOW_BGCNT(n) を使うこと (そうでないと一致しない)
  BgOfs bgofs[4];               // 0x0C, 直接読み書きせずに SHADOW_BGHOFS(n), SHADOW_BGVOFS(n), SET_SHADOW_BGOFS(n, x, y) を使うこと (そうでないと一致しない)
  struct BgAffineDstData bg2p;  // 0x1C, 使われてなさそう
  struct BgAffineDstData bg3p;  // 0x2C, 使われてなさそう
} WramVideoRegister;            // 60 bytes
static_assert(sizeof(WramVideoRegister) == 60);

extern WramVideoRegister gVideoRegBuffer;
extern const u32 gBgMapOffsets[134];  // 0x085222A0

void Bg_Reset(void);
void Bg_Flush(void);
void Bg_LoadMap(u8 bg16, const u32* tbl, u8 idx, s8 x8, s8 y8);
void Bg_LoadMapTo(BgMapEntry* dst, const u32* tbl, u8 idx, s8 x8, s8 y8);

#endif  // __INCLUDE_BG_H__
