#ifndef __INCLUDE_ENEMY_H__
#define __INCLUDE_ENEMY_H__

#include "constants/constants.h"
#include "enemy_id.h"
#include "entity.h"
#include "entity_macros.h"
#include "types.h"

// Entity.kind = 3(ENTITY_ENEMY)
struct Enemy {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
};
static_assert(sizeof(struct Enemy) == 196);

extern EntityHeader* gEnemyHeaderPtr;
extern Enemy gEnemies[18];

void InitEnemyHeader(EntityHeader* h, Enemy* p, s16 len);

typedef void (*EnemyFunc)(Enemy*);
typedef EnemyFunc EnemyRoutine[5];
extern const EnemyRoutine* const gEnemyFnTable[ENEMY_COUNT];

#define INIT_ENEMY_ROUTINE(entity, entityID) INIT_OBJECT_ENTITY(24, gEnemyFnTable, entity, entityID)
#define SET_ENEMY_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gEnemyFnTable, entity, modeID)

// --------------------------------------------

void DeleteEnemy(Entity* p);

bool32 IsFrozen(void* enemy_entity);

void TryDropEnemyDisk(Entity* p, Coords32* c);
#define DropEnemyDisk(enti, c) (TryDropEnemyDisk(((Entity*)(enti)), (c)))

#endif  // __INCLUDE_ENEMY_H__
