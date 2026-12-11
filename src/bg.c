#include "bg.h"

#include "global.h"

WramVideoRegister gVideoRegBuffer;  // 0x02002140

// SELF_REL_PTR(&tbl[idx]); tbl = gBgMapOffsets
static inline void* GetHdr(const u32* tbl, u8 idx) {
  tbl = (const u32*)((const char*)tbl + tbl[idx]);
  return (void*)&tbl[idx];
}

void Bg_Reset(void) {
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG_ALL_ON | DISPCNT_WIN1_ON);
  DmaFill32(3, 0, gVideoRegBuffer.bgcnt, sizeof(WramVideoRegister) - 4);
  SHADOW_BGCNT(0) = BGCNT_PRIORITY(0) | BGCNT_CHARBASE(2) | BGCNT_SCREENBASE(0) | BGCNT_TXT512x512;
  SHADOW_BGCNT(1) = BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2) | BGCNT_TXT512x256;
  SHADOW_BGCNT(2) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(4) | BGCNT_TXT512x256;
  SHADOW_BGCNT(3) = BGCNT_PRIORITY(3) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(8) | BGCNT_TXT512x256;
  Bg_Flush();
}

void Bg_Flush(void) {
  vu16 dispcnt = REG_DISPCNT;
  dispcnt &= 0xF0E8;
  gVideoRegBuffer.dispcnt &= 0x0F17;
  dispcnt |= gVideoRegBuffer.dispcnt;
  REG_DISPCNT = dispcnt;

  DmaCopy32(3, gVideoRegBuffer.bgcnt, REG_ADDR_BG0CNT, sizeof(WramVideoRegister) - 4);
}

/**
 * @brief VRAM内のBgMapにBgMapOffsets[idx]のBgMapデータをロードする
 * @param bg16 n = (bg16 / 16) = 0,1,2,3 となり BGnCNT を表す
 * @param tbl gBgMapOffsets (0x085222a0)
 * @param idx gBgMapOffsets のidx
 * @param x8 BgMapのX座標(タイル単位)
 * @param y8 BgMapのY座標(タイル単位)
 * @note 0x080041C4
 */
void Bg_LoadMap(u8 bg16, const u32* tbl, u8 idx, s8 x8, s8 y8) {
  BgMapEntry* dst = SCREEN_ADDR(bg16 >> 4);
  dst += (y8 * 32) + x8;

  {
    BgMapHeader* hdr = GetHdr(tbl, idx);
    u32 w8 = hdr->w;
    u16 h8 = hdr->h;
    u16* src = (u16*)&hdr[1];

    while (h8 > 0) {
      CpuCopy16(src, dst, w8 << 1);
      h8--;
      src += w8, dst += 32;
    }
  }
}

/**
 * @brief BgMapOffsets[n] を(x*8, y*8)にくるようにdst(BGMap)にロード
 * @note 0x08004248
 */
void Bg_LoadMapTo(BgMapEntry* _dst, const u32* tbl, u8 idx, s8 x8, s8 y8) {
  BgMapEntry* dst = &_dst[(y8 * 32) + x8];
  BgMapHeader* hdr = GetHdr(tbl, idx);
  u32 w8 = hdr->w;
  u16 h8 = hdr->h;
  u16* src = (u16*)(hdr + 1);

  while (h8 > 0) {
    CpuCopy16(src, dst, w8 << 1);
    h8--;
    src += w8, dst += 32;
  }
}
