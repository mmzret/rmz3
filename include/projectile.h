#ifndef __INCLUDE_PROJECTILE_H__
#define __INCLUDE_PROJECTILE_H__

#include "constants/constants.h"
#include "entity.h"
#include "entity_macros.h"
#include "hitbox.h"
#include "projectile_id.h"
#include "types.h"

// Entity.kind = 4(ENTITY_PROJECTILE)
// 敵側の ENTITY_WEAPON に相当?
struct Projectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
};  // 196 bytes
static_assert(sizeof(struct Projectile) == 196);

extern EntityHeader* gProjectileHeaderPtr;
extern Projectile gProjectiles[24];

void InitProjectileHeader(EntityHeader* h, Projectile* p, s16 len);

typedef void (*ProjectileFunc)(Projectile*);
typedef ProjectileFunc ProjectileRoutine[5];
extern const ProjectileRoutine* const gProjectileFnTable[PROJ_ENTITY_COUNT];

#define INIT_PROJECTILE_ROUTINE(entity, entityID) INIT_RENDER_ENTITY(8, gProjectileFnTable, entity, entityID)
#define SET_PROJECTILE_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gProjectileFnTable, entity, modeID)

// --------------------------------------------

void UpdateProjectiles(void);
void DeleteProjectile(Entity* p);

Entity* CreateLemon(Coords32* c, s32 r1, u8 r2);

#endif  // __INCLUDE_PROJECTILE_H__
