#ifndef __INCLUDE_SOLID_H__
#define __INCLUDE_SOLID_H__

#include "constants/constants.h"
#include "entity.h"
#include "entity_macros.h"
#include "hitbox.h"
#include "solid_id.h"
#include "types.h"

// Entity.kind = 6(ENTITY_SOLID)
struct Solid {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
};  // 196 bytes
static_assert(sizeof(struct Solid) == 196);

extern EntityHeader* gSolidHeaderPtr;
extern Solid gSolids[22];

void InitSolidHeader(EntityHeader* h, Solid* p, s16 len);

typedef void (*SolidFunc)(Solid*);
typedef SolidFunc SolidRoutine[5];
extern const SolidRoutine* const gSolidFnTable[SOLID_ENTITY_COUNT];

#define INIT_SOLID_ROUTINE(entity, entityID) INIT_OBJECT_ENTITY(30, gSolidFnTable, entity, entityID)
#define SET_SOLID_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gSolidFnTable, entity, modeID)

void DeleteSolid(HitboxEntity* p);
Solid* CreateLeafBurn(u8 id);
Solid* CreateRBaseElevator(u8 floor);

#endif  // __INCLUDE_SOLID_H__
