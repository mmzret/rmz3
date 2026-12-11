#ifndef __INCLUDE_HUD_H__
#define __INCLUDE_HUD_H__

#include "gba/gba.h"
#include "types.h"

typedef struct {
  BgMapEntry* bg0;  // 0x00
  u16 offset_y;     // 0x04
  Player* z;        // 0x08
  Boss* boss;       // 0x0C, 体力ゲージを右側に出すボス, NULL なら出さない
  s32* timeLeft;    // 0x10, e.g. Left time in Volcano Mid-boss room(Kill 25 Crossbynes)
} HUD;
static_assert(sizeof(HUD) == 20);

extern HUD gHUD;

void HUD_Reset(BgMapEntry* bg0);
void HUD_Draw(void);
void HUD_DrawTimeLeft(void);

#endif  // __INCLUDE_HUD_H__
