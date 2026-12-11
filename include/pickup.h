#ifndef __INCLUDE_PICKUP_H__
#define __INCLUDE_PICKUP_H__

#include "entity.h"
#include "entity_macros.h"
#include "pickup_id.h"
#include "types.h"

// Entity.kind = 7(ENTITY_ITEM), アイテム
struct Pickup {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 y;              // 0xB4
  Player* z;          // 0xB8, ゼロがアイテム拾うとセットされる
  u8 _[8];            // 0xBC, unused?
};  // 196 bytes
static_assert(sizeof(struct Pickup) == 196);

extern EntityHeader* gPickupHeaderPtr;
extern Pickup gPickups[10];

void InitPickupHeader(EntityHeader* h, Pickup* p, s16 len);

typedef void (*PickupFunc)(Pickup*);
typedef PickupFunc PickupRoutine[5];
extern const PickupRoutine* const gPickupFnTable[2];

// --------------------------------------------

#define INIT_ITEM_ROUTINE(entity, entityID) INIT_OBJECT_ENTITY(1, gPickupFnTable, entity, entityID)
#define SET_ITEM_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gPickupFnTable, entity, modeID)

// --------------------------------------------

void DeletePickup(Entity* p);

Entity* CreatePickupItem(u8 itemID, Coords32* c, u8 dropType);
Entity* CreateMapDisk(DiskNOu8 diskNo, Coords32* c, u8 r2);

#endif  // __INCLUDE_PICKUP_H__
