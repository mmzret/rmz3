#ifndef __INCLUDE_ENTITY_SYSTEM_H__
#define __INCLUDE_ENTITY_SYSTEM_H__

#include "entity_pool.h"
#include "renderer.h"
#include "types.h"

void ResetEntityEnvironment(void);

void UpdateEntities(EntityHeader* h);
void UpdateColliderEntities(EntityHeader* h);
void RegisterHitboxes(EntityHeader* h);
void RunDamageEffect(EntityHeader* h);

void DrawEntity(EntityHeader* h, Renderer* r);
void DrawCollidableEntity(EntityHeader* h, Renderer* r);
Entity* GetNearestEntity(EntityHeader* h, Coords32* c);

u16 countSpecificEntities1(EntityHeader* h, u8 id);
u16 countSpecificEntities2(EntityHeader* h, u8 id, u8 r2, u8 r3);

#endif  // __INCLUDE_ENTITY_SYSTEM_H__
