#include "window.h"

#include "global.h"

WramWindowRegister gWindowRegBuffer;

/**
 * @note 0x0800439C
 */
void Window_Reset(void) {
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
}

/**
 * @note 0x080043AC
 */
void Window_Flush(void) {
  vu16 dispcnt = REG_DISPCNT;
  dispcnt &= ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON);
  dispcnt |= gWindowRegBuffer.dispcnt;
  REG_DISPCNT = dispcnt;

  (*(vu32*)REG_ADDR_WIN0H) = gWindowRegBuffer.winH.word;
  (*(vu32*)REG_ADDR_WIN0V) = gWindowRegBuffer.winV.word;
  (*(vu32*)REG_ADDR_WININ) = *((u32*)&gWindowRegBuffer.winin);
}
