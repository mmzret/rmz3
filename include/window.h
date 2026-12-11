#ifndef __INCLUDE_WINDOW_H__
#define __INCLUDE_WINDOW_H__

#include "gba/gba.h"

typedef union {
  u32 word;        // 0x00
  u16 half[2];     // 0x00, win0, win1
} WindowRegister;  // 4 bytes
static_assert(sizeof(WindowRegister) == 4);

// Window register buffer on EWRAM (gWindowRegBuffer)
typedef struct WramWindowRegister {
  u16 dispcnt;          // 0x00, DISPCNTの bit13..15 (Window有効化周り), WramVideoRegister.dispcnt と OR したものが 実際のDISPCNT
  u16 _;                // 0x02, padding
  WindowRegister winH;  // 0x04, WINH, WIN0H + WIN1H
  WindowRegister winV;  // 0x08, WINV, WIN0V + WIN1V
  u8 winin[4];          // 0x0C, 0x04000048 (winin.0-7), 0x04000049 (winin.8-15), 0x0400004A (winout.0-7), 0x0400004B (winout.8-15)
} WramWindowRegister;   // 16 bytes
static_assert(sizeof(WramWindowRegister) == 16);

extern WramWindowRegister gWindowRegBuffer;

void Window_Reset(void);
void Window_Flush(void);

#endif  // __INCLUDE_WINDOW_H__
