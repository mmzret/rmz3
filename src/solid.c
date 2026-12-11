#include "solid.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"

EntityHeader* gSolidHeaderPtr;  // 0x020302F0

void InitSolidHeader(EntityHeader* h, Solid* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_SOLID, (Entity*)p, sizeof(Solid), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gSolidHeaderPtr = h;
}

void DeleteSolid(HitboxEntity* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

extern const SolidRoutine gIcebonRoutine;
extern const SolidRoutine gIcebonIceCubeRoutine;
extern const SolidRoutine gDoor2DBlueRoutine;
extern const SolidRoutine gBurningFlameRoutine;
extern const SolidRoutine gIronStarRoutine;
extern const SolidRoutine gHeavyCannonRoutine;
extern const SolidRoutine gLavaGeyserPlatformRoutine;
extern const SolidRoutine gLavaGeyserRoutine;
extern const SolidRoutine gLavaRiverPlatformRoutine;
extern const SolidRoutine gDoor3DRoutine;
extern const SolidRoutine gCrumblingRockRoutine;
extern const SolidRoutine gSolid11Routine;
extern const SolidRoutine gAnubisCoffinRoutine;
extern const SolidRoutine gSolid13Routine;
extern const SolidRoutine gLocomoIFPlatformRoutine;
extern const SolidRoutine gGlacierleIcicleRoutine;
extern const SolidRoutine gBlockBreakerRoutine;
extern const SolidRoutine gSubArcadiaPlatformRoutine;
extern const SolidRoutine gSnowboardRoutine;
extern const SolidRoutine gRBaseElevatorRoutine;
extern const SolidRoutine gDoor2DGrayVRoutine;
extern const SolidRoutine gScriptActorRoutine;
extern const SolidRoutine gDoor2DGrayHRoutine;
extern const SolidRoutine gTurtloidSRoutine;
extern const SolidRoutine gPhantomTeleporterRoutine;
extern const SolidRoutine gAreaX2WeilLaboPlatformRoutine;
extern const SolidRoutine gIceBlockRoutine;
extern const SolidRoutine gElectricFieldRoutine;
extern const SolidRoutine gMinigameNinjaStarRoutine;
extern const SolidRoutine gMobNPCRoutine;
extern const SolidRoutine gMainNPCRoutine;
extern const SolidRoutine gCyberSpaceDoorRoutine;
extern const SolidRoutine gLightSwitchRoutine;
extern const SolidRoutine gSolid33Routine;
extern const SolidRoutine gToggleSwitchRedRoutine;
extern const SolidRoutine gContainerRoutine;
extern const SolidRoutine gMissileFactoryPlatformRoutine;
extern const SolidRoutine gFlyingFishRoutine;
extern const SolidRoutine gSeagullsRoutine;
extern const SolidRoutine gCatRoutine;
extern const SolidRoutine gModPlantRoutine;
extern const SolidRoutine gVolcanoContainerRoutine;
extern const SolidRoutine gAmidaBarRoutine;
extern const SolidRoutine gGiantElevatorBreakableWallRoutine;
extern const SolidRoutine gCrumblingSnowRoutine;
extern const SolidRoutine gGiantElevatorPierRoutine;
extern const SolidRoutine gGiantElevatorPlatformRoutine;
extern const SolidRoutine gAnatreCubeRoutine;
extern const SolidRoutine gCielComputerRoutine;
extern const SolidRoutine gGraffitiRoutine;
extern const SolidRoutine gStructuralSteelRoutine;
extern const SolidRoutine gModElfRoutine;
extern const SolidRoutine gToggleSwitchYellowRoutine;
extern const SolidRoutine gOceanBreakableWallRoutine;
extern const SolidRoutine gSeaLevelButtonRoutine;
extern const SolidRoutine gChildreShipRoutine;

// clang-format off
const SolidRoutine* const gSolidFnTable[SOLID_ENTITY_COUNT] = {
    [SOLID_ICEBON] =                    &gIcebonRoutine,
    [SOLID_ICEBON_ICE] =                &gIcebonIceCubeRoutine,
    [SOLID_DOOR_2D_BLUE] =              &gDoor2DBlueRoutine,
    [SOLID_BURNING_FLAME] =             &gBurningFlameRoutine,
    [SOLID_IRON_STAR] =                   &gIronStarRoutine,
    [SOLID_HEAVY_CANNON] =              &gHeavyCannonRoutine,
    [SOLID_LAVA_GEYSER_PLATFORM] =      &gLavaGeyserPlatformRoutine,
    [SOLID_LAVA_GEYSER] =               &gLavaGeyserRoutine,
    [SOLID_LAVA_RIVER_PLATFORM] =       &gLavaRiverPlatformRoutine,
    [SOLID_DOOR_3D] =                   &gDoor3DRoutine,
    [SOLID_CRUMBLING_ROCK] =                   &gCrumblingRockRoutine,
    [SOLID_UNK_011] =                   &gSolid11Routine,
    [SOLID_ANUBIS_COFFIN] =             &gAnubisCoffinRoutine,
    [SOLID_UNK_013] =                   &gSolid13Routine,
    [SOLID_LOCOMOIF_PLATFORM] =         &gLocomoIFPlatformRoutine,
    [SOLID_GLACIERLE_ICICLE] =             &gGlacierleIcicleRoutine,
    [SOLID_BLOCK_BREAKER] =                   &gBlockBreakerRoutine,
    [SOLID_PLATFORM_SUBARCADIA] =       &gSubArcadiaPlatformRoutine,
    [SOLID_SNOWBOARD] =                 &gSnowboardRoutine,
    [SOLID_BASE_ELEVATOR] =             &gRBaseElevatorRoutine,
    [SOLID_DOOR_2D_GRAY_V] =            &gDoor2DGrayVRoutine,
    [SOLID_ACTOR] =              &gScriptActorRoutine,
    [SOLID_DOOR_2D_GRAY_H] =            &gDoor2DGrayHRoutine,
    [SOLID_TURTLOID_S] =                &gTurtloidSRoutine,
    [SOLID_PHANTOM_TELEPORTER] =        &gPhantomTeleporterRoutine,
    [SOLID_PLATFORM_AREAX2_WEILLABO] =  &gAreaX2WeilLaboPlatformRoutine,
    [SOLID_ICE_BLOCK] =                 &gIceBlockRoutine,
    [SOLID_ELECTRIC_FIELD] =                   &gElectricFieldRoutine,
    [SOLID_MG_NINJASTAR] =              &gMinigameNinjaStarRoutine,
    [SOLID_MOB_NPC] =                   &gMobNPCRoutine,
    [SOLID_MAIN_NPC] =                  &gMainNPCRoutine,
    [SOLID_CYBERSPACE_DOOR] =           &gCyberSpaceDoorRoutine,
    [SOLID_LIGHT_SWITCH] =              &gLightSwitchRoutine,
    [SOLID_PLATFORM_33] =               &gSolid33Routine,
    [SOLID_TOGGLE_SWITCH_RED] =         &gToggleSwitchRedRoutine,
    [SOLID_CONTAINER] =                 &gContainerRoutine,
    [SOLID_PLATFORM_MISSILE] =          &gMissileFactoryPlatformRoutine,
    [SOLID_FLYING_FISH] =               &gFlyingFishRoutine,
    [SOLID_SEAGULLS] =                  &gSeagullsRoutine,
    [SOLID_CAT] =                       &gCatRoutine,
    [SOLID_MOD_PLANT] =                 &gModPlantRoutine,
    [SOLID_VOLCANO_CONTAINER] =            &gVolcanoContainerRoutine,
    [SOLID_AMIDA_BAR] =                 &gAmidaBarRoutine,
    [SOLID_GIANT_ELEVATOR_BREAKABLE_WALL] =                   &gGiantElevatorBreakableWallRoutine,
    [SOLID_CRUMBLING_SNOW] =                   &gCrumblingSnowRoutine,
    [SOLID_GE_PIER] =                   &gGiantElevatorPierRoutine,
    [SOLID_GE_PLATFORM] =               &gGiantElevatorPlatformRoutine,
    [SOLID_ANATRE_CUBE] =               &gAnatreCubeRoutine,
    [SOLID_CIEL_COMPUTER] =             &gCielComputerRoutine,
    [SOLID_GRAFFITI] =                  &gGraffitiRoutine,
    [SOLID_STRUCTURAL_STEEL] =          &gStructuralSteelRoutine,
    [SOLID_MOD_ELF] =                   &gModElfRoutine,
    [SOLID_TOGGLE_SWITCH_YELLOW] =      &gToggleSwitchYellowRoutine,
    [SOLID_OCEAN_BREAKABLE_WALL] =            &gOceanBreakableWallRoutine,
    [SOLID_SEA_LV_BTN] =                &gSeaLevelButtonRoutine,
    [SOLID_CHILDRE_SHIP] =              &gChildreShipRoutine,
};
// clang-format on
