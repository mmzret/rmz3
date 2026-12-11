#include "blend.h"

#include "global.h"

WramBlendRegister gBlendRegBuffer;

// 0x08004370
void Blend_Reset(void) { gBlendRegBuffer.bldcnt = 0; }

void Blend_Flush(void) {
  REG_BLDALPHA = gBlendRegBuffer.bldalpha;
  REG_BLDY = gBlendRegBuffer.bldy;
  REG_BLDCNT = gBlendRegBuffer.bldcnt;
}
