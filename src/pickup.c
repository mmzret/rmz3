#include "pickup.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"

EntityHeader* gPickupHeaderPtr;

extern const PickupRoutine gPickupItemRoutine;
extern const PickupRoutine gPickupDiskRoutine;

const PickupRoutine* const gPickupFnTable[2] = {
    [ITEM_GENERAL] = &gPickupItemRoutine,
    [ITEM_DISK] = &gPickupDiskRoutine,
};  // 0x08371A10

void InitPickupHeader(EntityHeader* h, Pickup* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_ITEM, (void*)p, sizeof(Pickup), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gPickupHeaderPtr = h;
}

void DeletePickup(Entity* p) {
  p->flags &= ~DISPLAY;
  SET_ITEM_ROUTINE(p, ENTITY_EXIT);
}
