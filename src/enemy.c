#include "enemy.h"

#include "entity.h"
#include "entity_system.h"
#include "global.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "weapon.h"

EntityHeader* gEnemyHeaderPtr = NULL;  // 0x020302A8

Enemy gEnemies[18];  // 0x03004B80

void InitEnemyHeader(EntityHeader* h, Enemy* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_ENEMY, (Entity*)p, sizeof(Enemy), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gEnemyHeaderPtr = h;
}

void DeleteEnemy(Entity* p) {
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 0x0806364C, 本当は引数の型は (Enemy*) だけど cast面倒くさいから void* で
bool32 IsFrozen(void* enemy_entity) {
  bool32 result = FALSE;
  if (FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED) || (((Entity*)enemy_entity)->flags2 & STOPPED)) {
    result = TRUE;
  }
  return result;
}

static Enemy* unused_08063674(Entity* e) {
  Enemy* p = (Enemy*)GetNearestEntity(gZeroHeaderPtr, &e->pos);
  if (p == NULL) {
    return NULL;
  }
  return p;
}

static Entity* Unused_08063690(u8 n) {
  EntityHeader* h = gZeroHeaderPtr;
  Entity* p = GetEntityList(h);

  while (p != (Entity*)(&h->tail)) {
    if (p->work[0] == n) return p;
    p = GetNextEntity(h);
  }
  return NULL;
}

static Entity* unused_080636d4(Entity* q) {
  Entity* p = GetNearestEntity(gWeaponHeaderPtr, &q->pos);
  if (p == NULL) {
    return NULL;
  }
  return p;
}

static Coords32* unused_080636f0(Entity* q) {
  Entity* p = GetNearestEntity(gWeaponHeaderPtr, &q->pos);
  if (p != NULL) return &p->pos;
  return NULL;
}

static u16 unused_CountSpecificZako(void* _, u8 id) { return countSpecificEntities1(gEnemyHeaderPtr, id); }

static u16 unused_CountSpecificProjectile(void* _, u8 id, u8 r2, u8 r3) { return countSpecificEntities2(gProjectileHeaderPtr, id, r2, r3); }

extern const EnemyRoutine gPantheonGuardianRoutine;
extern const EnemyRoutine gPantheonHunterRoutine;
extern const EnemyRoutine gMegamilpaNodeRoutine;
extern const EnemyRoutine gShotcounterRoutine;
extern const EnemyRoutine gBatringRoutine;
extern const EnemyRoutine gPillerCannonRoutine;
extern const EnemyRoutine gGrandCannonRoutine;
extern const EnemyRoutine gShrimporinRoutine;
extern const EnemyRoutine gOmegaWhiteHandRoutine;
extern const EnemyRoutine gFlopperRoutine;
extern const EnemyRoutine gLamplortRoutine;
extern const EnemyRoutine gGyroCannonRoutine;
extern const EnemyRoutine gLemminglesNestRoutine;
extern const EnemyRoutine gLemminglesRoutine;
extern const EnemyRoutine gTopGabyoallRoutine;
extern const EnemyRoutine gSharksealXRoutine;
extern const EnemyRoutine gVolcanoBombRoutine;
extern const EnemyRoutine gCarryArmRoutine;
extern const EnemyRoutine gPantheonAquaRoutine;
extern const EnemyRoutine gChildreObjRoutine;
extern const EnemyRoutine gSnakecordRoutine;
extern const EnemyRoutine gHammerRoutine;
extern const EnemyRoutine gPurpleNerpleRoutine;
extern const EnemyRoutine gWormerRockDroneRoutine;
extern const EnemyRoutine gVolcaireRoutine;
extern const EnemyRoutine gTileCannonRoutine;
extern const EnemyRoutine gShellunoRoutine;
extern const EnemyRoutine gDeathtanzRockRoutine;
extern const EnemyRoutine gHeavyCannonBallRoutine;
extern const EnemyRoutine gWormerSnowBallRoutine;
extern const EnemyRoutine gBeetankRoutine;
extern const EnemyRoutine gSwordyRoutine;
extern const EnemyRoutine gPuffyRoutine;
extern const EnemyRoutine gCrossbyneRoutine;
extern const EnemyRoutine gBurnableWoodRoutine;
extern const EnemyRoutine gMellnetRoutine;
extern const EnemyRoutine gHellBouncerRoutine;
extern const EnemyRoutine gPantheonZombieRoutine;
extern const EnemyRoutine gPantheonAquaModObjRoutine;
extern const EnemyRoutine gGlacierleAtkArmRoutine;
extern const EnemyRoutine gOmegaGoldHandRoutine;
extern const EnemyRoutine gEyeCannonRoutine;
extern const EnemyRoutine gBlizzackSubRoutine;
extern const EnemyRoutine gCapsuleCannonRoutine;
extern const EnemyRoutine gPantheonBomberRoutine;
extern const EnemyRoutine gHanumachineObjRoutine;
extern const EnemyRoutine gGallisniRoutine;
extern const EnemyRoutine gMothjiroRoutine;
extern const EnemyRoutine gMettaurRoutine;
extern const EnemyRoutine gPantheonBaseRoutine;
extern const EnemyRoutine gHanumachineNecroRoutine;
extern const EnemyRoutine gCarrybeeGRoutine;
extern const EnemyRoutine gOmegaZeroRockRoutine;
extern const EnemyRoutine gOmegaGoldSwordRoutine;
extern const EnemyRoutine gGeneratorCannonRoutine;
extern const EnemyRoutine gDeathlockRoutine;
extern const EnemyRoutine gClavekerRoutine;
extern const EnemyRoutine gSeimeranRoutine;
extern const EnemyRoutine gPetatriaRoutine;
extern const EnemyRoutine gPhantomSubRoutine;
extern const EnemyRoutine gOmegaZX_XRoutine;
extern const EnemyRoutine gReactorCoreSwitchRoutine;
extern const EnemyRoutine gShotloidRoutine;
extern const EnemyRoutine gCoolantGasRoutine;
extern const EnemyRoutine gPantheonFistRoutine;
extern const EnemyRoutine gShellcrawlerRoutine;
extern const EnemyRoutine gCannonHopperRoutine;
extern const EnemyRoutine gCattatankRoutine;
extern const EnemyRoutine gLeviathanMinigameEnemyRoutine;
extern const EnemyRoutine gHarpuiaMinigameEnemyRoutine;
extern const EnemyRoutine gCielMinigameEnemy1Routine;
extern const EnemyRoutine gCielMinigameEnemy2Routine;
extern const EnemyRoutine gBossSlashedHalfRoutine;

// clang-format off
const EnemyRoutine* const gEnemyFnTable[ENEMY_COUNT] = {
  [ENEMY_P_GUARDIAN] =  &gPantheonGuardianRoutine,
  [ENEMY_P_HUNTER] =  &gPantheonHunterRoutine,
  [ENEMY_MEGAMILPA_NODE] =  &gMegamilpaNodeRoutine,
  [ENEMY_SHOTCOUNTER] =  &gShotcounterRoutine,
  [ENEMY_BATRING] =  &gBatringRoutine,
  [ENEMY_PILLER_CANNON] =  &gPillerCannonRoutine,
  [ENEMY_GRAND_CANNON] =  &gGrandCannonRoutine,
  [ENEMY_SHRIMPORIN] =  &gShrimporinRoutine,
  [ENEMY_OMEGA1W_HAND] =  &gOmegaWhiteHandRoutine,
  [ENEMY_FLOPPER] =  &gFlopperRoutine,
  [ENEMY_LAMPLORT] = &gLamplortRoutine,
  [ENEMY_GYRO_CANNON] = &gGyroCannonRoutine,
  [ENEMY_LEMMINGLES_NEST] = &gLemminglesNestRoutine,
  [ENEMY_LEMMINGLES] = &gLemminglesRoutine,
  [ENEMY_TOP_GABYOALL] = &gTopGabyoallRoutine,
  [ENEMY_SHARKSEAL_X] = &gSharksealXRoutine,
  [ENEMY_VOLCANO_BOMB] = &gVolcanoBombRoutine,
  [ENEMY_CARRY_ARM] = &gCarryArmRoutine,
  [ENEMY_P_AQUA] = &gPantheonAquaRoutine,
  [ENEMY_CHILDRE_OBJ] = &gChildreObjRoutine,
  [ENEMY_SNAKECORD] = &gSnakecordRoutine,
  [ENEMY_HAMMER] = &gHammerRoutine,
  [ENEMY_PURPLE_NERPLE] = &gPurpleNerpleRoutine,
  [ENEMY_WORMER_ROCK_DRONE] = &gWormerRockDroneRoutine,
  [ENEMY_VOLCAIRE] = &gVolcaireRoutine,
  [ENEMY_TILE_CANNON] = &gTileCannonRoutine,
  [ENEMY_SHELLUNO] = &gShellunoRoutine,
  [ENEMY_DEATHTANZ_ROCK] = &gDeathtanzRockRoutine,
  [ENEMY_HEAVY_CANNON_BALL] = &gHeavyCannonBallRoutine,
  [ENEMY_WORMER_SNOW_BALL] = &gWormerSnowBallRoutine,
  [ENEMY_BEETANK] = &gBeetankRoutine,
  [ENEMY_SWORDY] = &gSwordyRoutine,
  [ENEMY_PUFFY] = &gPuffyRoutine,
  [ENEMY_CROSSBYNE] = &gCrossbyneRoutine,
  [ENEMY_BURNABLE_WOOD] = &gBurnableWoodRoutine,
  [ENEMY_MELLNET] = &gMellnetRoutine,
  [ENEMY_HELL_BOUNCER] = &gHellBouncerRoutine,
  [ENEMY_P_ZOMBIE] = &gPantheonZombieRoutine,
  [ENEMY_P_AQUA_MOD_OBJ] = &gPantheonAquaModObjRoutine,
  [ENEMY_GLACIERLE_ARM] = &gGlacierleAtkArmRoutine,
  [ENEMY_OMEGA1G_HAND] = &gOmegaGoldHandRoutine,
  [ENEMY_EYE_CANNON] = &gEyeCannonRoutine,
  [ENEMY_BLIZZACK_SUB] = &gBlizzackSubRoutine,
  [ENEMY_CAPSULE_CANNON] = &gCapsuleCannonRoutine,
  [ENEMY_P_BOMBER] = &gPantheonBomberRoutine,
  [ENEMY_HANUMACHINE_OBJ] = &gHanumachineObjRoutine,
  [ENEMY_GALLISNI] = &gGallisniRoutine,
  [ENEMY_MOTHJIRO] = &gMothjiroRoutine,
  [ENEMY_METTAUR] = &gMettaurRoutine,
  [ENEMY_P_BASE] = &gPantheonBaseRoutine,
  [ENEMY_HANUMACHINE_NECRO] = &gHanumachineNecroRoutine,
  [ENEMY_CARRYBEE_G] = &gCarrybeeGRoutine,
  [ENEMY_OZ_ROCK] = &gOmegaZeroRockRoutine,
  [ENEMY_OMEGA1G_SWORD] = &gOmegaGoldSwordRoutine,
  [ENEMY_GENERATOR_CANNON] = &gGeneratorCannonRoutine,
  [ENEMY_DEATHLOCK] = &gDeathlockRoutine,
  [ENEMY_CLAVEKER] = &gClavekerRoutine,
  [ENEMY_SEIMERAN] = &gSeimeranRoutine,
  [ENEMY_PETATRIA] = &gPetatriaRoutine,
  [ENEMY_PHANTOM_SUB] = &gPhantomSubRoutine,
  [ENEMY_OMEGA_ZX_X] = &gOmegaZX_XRoutine,
  [ENEMY_REACTOR_CORE_SWITCH] = &gReactorCoreSwitchRoutine,
  [ENEMY_SHOTLOID] = &gShotloidRoutine,
  [ENEMY_COOLANT_GAS] = &gCoolantGasRoutine,
  [ENEMY_P_FIST] = &gPantheonFistRoutine,
  [ENEMY_SHELLCRAWLER] = &gShellcrawlerRoutine,
  [ENEMY_CANNON_HOPPER] = &gCannonHopperRoutine,
  [ENEMY_CATTATANK] = &gCattatankRoutine,
  [ENEMY_LEVIATHAN_MG] = &gLeviathanMinigameEnemyRoutine,
  [ENEMY_HARPUIA_MG] = &gHarpuiaMinigameEnemyRoutine,
  [ENEMY_CIEL_MG_1] = &gCielMinigameEnemy1Routine,
  [ENEMY_CIEL_MG_2] = &gCielMinigameEnemy2Routine,
  [ENEMY_BOSS_SLASHED_HALF] = &gBossSlashedHalfRoutine,
};
// clang-format on
