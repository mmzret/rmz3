#include "projectile.h"

#include "entity.h"
#include "entity_system.h"
#include "global.h"
#include "stagerun.h"
#include "vm.h"
#include "weapon.h"

EntityHeader* gProjectileHeaderPtr = NULL;  // 0x020302B8
bool8 gIsLemonCollisionRemoved = FALSE;     // 0x020302BC, 敵が撃った豆の当たり判定を消して見かけだけ残しておく(エリア移動時用)

Projectile gProjectiles[24];  // 0x03003920

void InitProjectileHeader(EntityHeader* h, Projectile* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_PROJECTILE, (Entity*)p, sizeof(Projectile), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gProjectileHeaderPtr = h;
}

void UpdateProjectiles(void) {
  Entity* p;
  EntityHeader* h = gProjectileHeaderPtr;
  if ((gStageRun.id != ST_SPACECRAFT) && (((!(gStageRun.missionStatus & MISSION_STAY)) || (gStageRun.vm.active & VM_ACTIVE) || (gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) || gInChat || gIsUsingDoor3D)) {
    gIsLemonCollisionRemoved = TRUE;
  } else {
    gIsLemonCollisionRemoved = FALSE;
  }

  p = StartEntityListIteration(h);

  while (p != (Entity*)&h->tail) {
    ((EntityFunc)p->onUpdate)(p);
    p = GetNextEntity(h);
  }
}

void DeleteProjectile(Entity* p) {
  p->flags &= ~DISPLAY;
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static Coords32* unused_0809c978(Entity* q) {
  Entity* p = GetNearestEntity(gWeaponHeaderPtr, &q->pos);
  if (p != NULL) return &p->pos;
  return NULL;
}

extern const ProjectileRoutine gLemonRoutine;
extern const ProjectileRoutine gShotcounterBulletRoutine;
extern const ProjectileRoutine gPAquaHarpoonRoutine;
extern const ProjectileRoutine gGrandCannonBombRoutine;
extern const ProjectileRoutine gOmega1wLaserRoutine;
extern const ProjectileRoutine gOmega1wHoopShotRoutine;
extern const ProjectileRoutine gLamplortFlameRoutine;
extern const ProjectileRoutine gProjectile7Routine;
extern const ProjectileRoutine gProjectile8Routine;
extern const ProjectileRoutine gBlazinProjectileRoutine;
extern const ProjectileRoutine gBlazinTailRoutine;
extern const ProjectileRoutine gEarShotRoutine;
extern const ProjectileRoutine gVolteelProjectileRoutine;
extern const ProjectileRoutine gBabyElfProjectileRoutine;
extern const ProjectileRoutine gDeathtanzProjectileRoutine;
extern const ProjectileRoutine gHellbatProjectileRoutine;
extern const ProjectileRoutine gBeetankShotRoutine;
extern const ProjectileRoutine gPuffyBubbleRoutine;
extern const ProjectileRoutine gBeeServerHoneyRoutine;
extern const ProjectileRoutine gTretistaProjectileRoutine;
extern const ProjectileRoutine gAnubisRodRoutine;
extern const ProjectileRoutine gPantheonAquaModProjectileRoutine;
extern const ProjectileRoutine gCubitProjectileRoutine;
extern const ProjectileRoutine gLocomoIFProjectileRoutine;
extern const ProjectileRoutine gCopyXTackleRoutine;
extern const ProjectileRoutine gCopyXNormalShotRoutine;
extern const ProjectileRoutine gCopyXFireShotRoutine;
extern const ProjectileRoutine gCopyXElecIceShotRoutine;
extern const ProjectileRoutine gCopyXChargeRoutine;
extern const ProjectileRoutine gCopyXReflectLaserRoutine;
extern const ProjectileRoutine gGlacierleIceShardRoutine;
extern const ProjectileRoutine gBlizzackHornMissileRoutine;
extern const ProjectileRoutine gBlizzackProjectile2Routine;
extern const ProjectileRoutine gOmega1gLaserRoutine;
extern const ProjectileRoutine gOmega1gHoopShotRoutine;
extern const ProjectileRoutine gPBombRoutine;
extern const ProjectileRoutine gHanumachineProjectileRoutine;
extern const ProjectileRoutine gCarrybeeGMissileRoutine;
extern const ProjectileRoutine gOmegaZeroProjectileRoutine;
extern const ProjectileRoutine gClavekerYellowBallsRoutine;
extern const ProjectileRoutine gPhantomProjectileRoutine;
extern const ProjectileRoutine gOmegaZXProjectileRoutine;
extern const ProjectileRoutine gShotloidProjectileRoutine;
extern const ProjectileRoutine gShellcrawlerProjectileRoutine;
extern const ProjectileRoutine gSpearookBoomerangRoutine;
extern const ProjectileRoutine gMinigameProjectileRoutine;
extern const ProjectileRoutine gCielMinigameProjectileRoutine;
extern const ProjectileRoutine gChildreShipSonicBoomRoutine;

// clang-format off
const ProjectileRoutine *const gProjectileFnTable[PROJ_ENTITY_COUNT] = {
    [PROJ_LEMON] =               &gLemonRoutine,
    [PROJ_SHOTCOUNTER_BULLET] =  &gShotcounterBulletRoutine,
    [PROJ_2] =                   &gPAquaHarpoonRoutine,
    [PROJ_3] =                   &gGrandCannonBombRoutine,
    [PROJ_4] =                   &gOmega1wLaserRoutine,
    [PROJ_5] =                   &gOmega1wHoopShotRoutine,
    [PROJ_6] =                   &gLamplortFlameRoutine,
    [PROJ_7] =                   &gProjectile7Routine,
    [PROJ_8] =                   &gProjectile8Routine,
    [PROJ_9] =                   &gBlazinProjectileRoutine,
    [PROJ_10] =                  &gBlazinTailRoutine,
    [PROJ_11] =                  &gEarShotRoutine,
    [PROJ_12] =                  &gVolteelProjectileRoutine,
    [PROJ_13] =                  &gBabyElfProjectileRoutine,
    [PROJ_14] =                  &gDeathtanzProjectileRoutine,
    [PROJ_15] =                  &gHellbatProjectileRoutine,
    [PROJ_16] =                  &gBeetankShotRoutine,
    [PROJ_17] =                  &gPuffyBubbleRoutine,
    [PROJ_18] =                  &gBeeServerHoneyRoutine,
    [PROJ_19] =                  &gTretistaProjectileRoutine,
    [PROJ_20] =                  &gAnubisRodRoutine,
    [PROJ_21] =                  &gPantheonAquaModProjectileRoutine,
    [PROJ_22] =                  &gCubitProjectileRoutine,
    [PROJ_23] =                  &gLocomoIFProjectileRoutine,
    [PROJ_24] =                  &gCopyXTackleRoutine,
    [PROJ_25] =                  &gCopyXNormalShotRoutine,
    [PROJ_26] =                  &gCopyXFireShotRoutine,
    [PROJ_27] =                  &gCopyXElecIceShotRoutine,
    [PROJ_28] =                  &gCopyXChargeRoutine,
    [PROJ_29] =                  &gCopyXReflectLaserRoutine,
    [PROJ_30] =                  &gGlacierleIceShardRoutine,
    [PROJ_31] =                  &gBlizzackHornMissileRoutine,
    [PROJ_32] =                  &gBlizzackProjectile2Routine,
    [PROJ_33] =                  &gOmega1gLaserRoutine,
    [PROJ_34] =                  &gOmega1gHoopShotRoutine,
    [PROJ_35] =                  &gPBombRoutine,
    [PROJ_36] =                  &gHanumachineProjectileRoutine,
    [PROJ_37] =                  &gCarrybeeGMissileRoutine,
    [PROJ_OMEGA_ZERO] =          &gOmegaZeroProjectileRoutine,
    [PROJ_39] =                  &gClavekerYellowBallsRoutine,
    [PROJ_40] =                  &gPhantomProjectileRoutine,
    [PROJ_41] =                  &gOmegaZXProjectileRoutine,
    [PROJ_42] =                  &gShotloidProjectileRoutine,
    [PROJ_43] =                  &gShellcrawlerProjectileRoutine,
    [PROJ_44] =                  &gSpearookBoomerangRoutine,
    [PROJ_45] =                  &gMinigameProjectileRoutine,
    [PROJ_46] =                  &gCielMinigameProjectileRoutine,
    [PROJ_47] =                  &gChildreShipSonicBoomRoutine,
};
// clang-format on
