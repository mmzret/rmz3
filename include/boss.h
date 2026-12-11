#ifndef __INCLUDE_BOSS_H__
#define __INCLUDE_BOSS_H__

#include "boss_id.h"
#include "entity.h"
#include "entity_macros.h"
#include "gba/gba.h"

// Entity.kind = 2(ENTITY_BOSS), ボス(中ボス含む)
struct Boss {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[48];      // 0xB4
};
static_assert(sizeof(struct Boss) == 228);

extern EntityHeader* gBossHeaderPtr;
extern Boss gBosses[5];

void InitBossHeader(EntityHeader* h, Boss* p, s16 len);

struct HitboxDef;

typedef void (*BossFunc)(Boss*);
typedef BossFunc BossRoutine[5];
extern const BossRoutine* const gBossFnTable[BOSS_ENTITY_COUNT];

#define INIT_BOSS_ROUTINE(entity, entityID) INIT_OBJECT_ENTITY(24, gBossFnTable, entity, entityID)
#define SET_BOSS_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gBossFnTable, entity, modeID)

// --------------------------------------------

void DeleteBoss(Entity* p);
void ResetBossBody(Boss* p, const struct HitboxDef* collisions, s16 hp);

#endif  // __INCLUDE_BOSS_H__
