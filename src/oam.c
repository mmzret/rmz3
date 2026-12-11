#include "oam.h"

#include "global.h"

OamManager gOamManager;

void Oam_Reset(void) {
  gOamManager.dispcnt = DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON;
  gOamManager.next = gOamManager.buf;
  DmaFill32(3, 0x200, gOamManager.buf, OAM_SIZE);
  Oam_Flush();
}

// 使っていない枠を隠してから OAM の写しを OAM に転送し, 次に書く枠を先頭に戻す
void Oam_Flush(void) {
  vu16 dispcnt = REG_DISPCNT;
  OamData* end = &gOamManager.buf[ARRAY_COUNT(gOamManager.buf)];
  OamData* oam = gOamManager.next;

  dispcnt &= ~DISPCNT_OBJ_ON;
  dispcnt |= gOamManager.dispcnt;
  REG_DISPCNT = dispcnt;

  while (oam < end) {
    *(u16*)oam = 0x200;
    oam++;
  }
  DmaCopy32(3, gOamManager.buf, OAM, OAM_SIZE);
  gOamManager.next = gOamManager.buf;
}
