#include "mosaic.h"

#include "global.h"

u16 gMOSAIC;

void Mosaic_Reset(void) { gMOSAIC = 0; }

void Mosaic_Flush(void) { REG_MOSAIC = gMOSAIC; }
