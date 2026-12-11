#ifndef __INCLUDE_STAGE_SNOWY_PLAINS_H__
#define __INCLUDE_STAGE_SNOWY_PLAINS_H__

#include "gba/gba.h"
#include "types.h"

struct StageRun;

s16 SnowyPlains_MissionUpdate(struct StageRun* p);
s16 SnowyPlains_FreeUpdate(struct StageRun* p);
void SnowyPlains_RemoveCrumblingSnow(Coords32* c);

#endif  // __INCLUDE_STAGE_SNOWY_PLAINS_H__
