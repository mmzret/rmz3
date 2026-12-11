#ifndef __INCLUDE_BLEND_H__
#define __INCLUDE_BLEND_H__

#include "gba/gba.h"

// Video register buffer on EWRAM (gBlendRegBuffer)
typedef struct WramBlendRegister {
  u16 bldcnt;    // 0x00
  u16 bldalpha;  // 0x02
  u16 bldy;      // 0x04
  u16 _;         // 0x06, padding
} WramBlendRegister;
static_assert(sizeof(WramBlendRegister) == 8);

extern WramBlendRegister gBlendRegBuffer;

void Blend_Reset(void);
void Blend_Flush(void);

#endif  // __INCLUDE_BLEND_H__
