#include "vfx.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"

EntityHeader* gVFXHeaderPtr = NULL;  // 0x020302EC
VFX gVFXs[64];                       // 0x03005950

void InitVFXHeader(EntityHeader* h, VFX* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_VFX, (Entity*)p, sizeof(VFX), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gVFXHeaderPtr = h;
}

void UpdateVFXs(void) {
  EntityHeader* h = gVFXHeaderPtr;
  Entity* p = StartEntityListIteration(h);

  while (p != ((void*)&h->tail)) {
    if (gPause) {
      if (p->id == VFX_ELF_PARTICLE) ((EntityFunc)(p->onUpdate))(p);
    } else {
      ((EntityFunc)(p->onUpdate))(p);
    }
    p = GetNextEntity(h);
  }
}

void DeleteVFX(Entity* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

extern const VFXRoutine gBattleVFXRoutine;
extern const VFXRoutine gBubbleRoutine;
extern const VFXRoutine gChargeEffectRoutine;
extern const VFXRoutine gTiunTiunRoutine;
extern const VFXRoutine gPlayerVFXRoutine;
extern const VFXRoutine gDashAfterImageRoutine;
extern const VFXRoutine gCrescentVFXRoutine;
extern const VFXRoutine gScaledDashDustRoutine;
extern const VFXRoutine gThunderEffectRoutine;
extern const VFXRoutine gFlameEffectRoutine;
extern const VFXRoutine gIceEffectRoutine;
extern const VFXRoutine gRippleRoutine;
extern const VFXRoutine gTelopRoutine;
extern const VFXRoutine gEmotionBubbleRoutine;
extern const VFXRoutine gBrokenPartRoutine;
extern const VFXRoutine gPGuardianDebrisRoutine;
extern const VFXRoutine gPHunterDebrisRoutine;
extern const VFXRoutine gMegamilpaVFXRoutine;
extern const VFXRoutine gShotcounterDebrisRoutine;
extern const VFXRoutine gBatringDebrisRoutine;
extern const VFXRoutine gSharksealXDebrisRoutine;
extern const VFXRoutine gDebrisRoutine;
extern const VFXRoutine gShrimporinVFXRoutine;
extern const VFXRoutine gOmega1wVFXRoutine;
extern const VFXRoutine gIcebonMistRoutine;
extern const VFXRoutine gGyroCannonDebrisRoutine;
extern const VFXRoutine gLamplortDebrisRoutine;
extern const VFXRoutine gBurningFlameFXRoutine;
extern const VFXRoutine gBlazinSlashedHalfRoutine;
extern const VFXRoutine gChildreVFXRoutine;
extern const VFXRoutine gPAquaVFXRoutine;
extern const VFXRoutine gSnakecordVFXRoutine;
extern const VFXRoutine gBallChainRoutine;
extern const VFXRoutine gOrWormerDustCloudRoutine;
extern const VFXRoutine gVolteelVFXRoutine;
extern const VFXRoutine gBabyElfVFXRoutine;
extern const VFXRoutine gShellunoDebrisRoutine;
extern const VFXRoutine gCircleWindowRoutine;
extern const VFXRoutine gDeathtanzVFXRoutine;
extern const VFXRoutine gHellbatVFXRoutine;
extern const VFXRoutine gExlifeIndicatorRoutine;
extern const VFXRoutine gFrozenGeyserShardRoutine;
extern const VFXRoutine gVirusDeletionRoutine;
extern const VFXRoutine gIceballParticleRoutine;
extern const VFXRoutine gTretistaVFXRoutine;
extern const VFXRoutine gAnubisVFXRoutine;
extern const VFXRoutine gElfParticleRoutine;
extern const VFXRoutine gPAquaModVFXRoutine;
extern const VFXRoutine gCubitVFXRoutine;
extern const VFXRoutine gLocomoIFDebrisRoutine;
extern const VFXRoutine gCopyXAuraRoutine;
extern const VFXRoutine gCopyXIcePtclRoutine;
extern const VFXRoutine gIcicleParticleRoutine;
extern const VFXRoutine gCopyXGlowRoutine;
extern const VFXRoutine gCopyXLaserPtclRoutine;
extern const VFXRoutine gBlizzackVFXRoutine;
extern const VFXRoutine gOmega1gVFXRoutine;
extern const VFXRoutine gPBomberDebrisRoutine;
extern const VFXRoutine gCapsuleCannonDebrisRoutine;
extern const VFXRoutine gMothjiroVFXRoutine;
extern const VFXRoutine gMettaurPropellerDebrisRoutine;
extern const VFXRoutine gCarrybeeGDebrisRoutine;
extern const VFXRoutine gOmegaZeroVFXRoutine;
extern const VFXRoutine gDeathlockDebrisRoutine;
extern const VFXRoutine gClavekerDebrisRoutine;
extern const VFXRoutine gPetatriaDebrisRoutine;
extern const VFXRoutine gPhantomBurstRoutine;
extern const VFXRoutine gOmegaZXVFXRoutine;
extern const VFXRoutine gActorVFXRoutine;
extern const VFXRoutine gMissionSelectRoutine;
extern const VFXRoutine gShellcrawlerDebrisRoutine;
extern const VFXRoutine gCannonHopperDebrisRoutine;
extern const VFXRoutine gCyberSpaceElfRoutine;
extern const VFXRoutine gCattatankDebrisRoutine;
extern const VFXRoutine gBossExplosionRoutine;
extern const VFXRoutine gMinigameVFXRoutine;
extern const VFXRoutine gCielBonusRoutine;
extern const VFXRoutine gCielScoreRoutine;
extern const VFXRoutine gSnowRoutine;
extern const VFXRoutine gSmallNumberRoutine;
extern const VFXRoutine gMinigameMellnetDebrisRoutine;
extern const VFXRoutine gExceedBusterNeoWindowRoutine;
extern const VFXRoutine gTripleLaserWindowRoutine;

// clang-format off
const VFXRoutine* const gVFXFnTable[VFX_COUNT] = {
    [VFX_BATTLE] =  &gBattleVFXRoutine,
    [VFX_BUBBLE] = &gBubbleRoutine,
    [VFX_Z_CHARGE] =  &gChargeEffectRoutine,
    [VFX_UNUSED_3] =  &gBattleVFXRoutine,
    [VFX_TIUN_TIUN] =  &gTiunTiunRoutine,
    [VFX_PLAYER] =  &gPlayerVFXRoutine,
    [VFX_AFTER_IMAGE] =  &gDashAfterImageRoutine,
    [VFX_CRESCENT] =  &gCrescentVFXRoutine,
    [VFX_SCALED_DASH_DUST] =  &gScaledDashDustRoutine,
    [VFX_THUNDER_EFFECT] =  &gThunderEffectRoutine,
    [VFX_FLAME_EFFECT] = &gFlameEffectRoutine,
    [VFX_ICE_EFFECT] = &gIceEffectRoutine,
    [VFX_RIPPLE] = &gRippleRoutine,
    [VFX_UNUSED_13] = &gBattleVFXRoutine,
    [VFX_TELOP] = &gTelopRoutine,
    [VFX_EMOTION_BUBBLE] = &gEmotionBubbleRoutine,
    [VFX_BROKEN_PART] = &gBrokenPartRoutine,
    [VFX_PGUARDIAN_DEBRIS] = &gPGuardianDebrisRoutine,
    [VFX_PHUNTER_DEBRIS] = &gPHunterDebrisRoutine,
    [VFX_MEGAMILPA] = &gMegamilpaVFXRoutine,
    [VFX_SHOTCOUNTER_DEBRIS] = &gShotcounterDebrisRoutine,
    [VFX_BATRING_DEBRIS] = &gBatringDebrisRoutine,
    [VFX_SHARKSEAL_X_DEBRIS] = &gSharksealXDebrisRoutine,
    [VFX_DEBRIS] = &gDebrisRoutine,
    [VFX_SHRIMPORIN] = &gShrimporinVFXRoutine,
    [VFX_OMEGA1W] = &gOmega1wVFXRoutine,
    [VFX_ICEBON_MIST] = &gIcebonMistRoutine,
    [VFX_GYRO_CANNON_DEBRIS] = &gGyroCannonDebrisRoutine,
    [VFX_LAMPLORT_DEBRIS] = &gLamplortDebrisRoutine,
    [VFX_BURNING_FLAME_FX] = &gBurningFlameFXRoutine,
    [VFX_BLAZIN_SLASHED_HALF] = &gBlazinSlashedHalfRoutine,
    [VFX_CHILDRE] = &gChildreVFXRoutine,
    [VFX_P_AQUA] = &gPAquaVFXRoutine,
    [VFX_SNAKECORD] = &gSnakecordVFXRoutine,
    [VFX_BALLCHAIN] = &gBallChainRoutine,
    [VFX_ORWORMER_DUST_CLOUD] = &gOrWormerDustCloudRoutine,
    [VFX_VOLTEEL] = &gVolteelVFXRoutine,
    [VFX_BABY_ELF] = &gBabyElfVFXRoutine,
    [VFX_SHELLUNO_DEBRIS] = &gShellunoDebrisRoutine,
    [VFX_CIRCLE_WINDOW] = &gCircleWindowRoutine,
    [VFX_DEATHTANZ] = &gDeathtanzVFXRoutine,
    [VFX_HELLBAT] = &gHellbatVFXRoutine,
    [VFX_EXLIFE_INDICATOR] = &gExlifeIndicatorRoutine,
    [VFX_FROZEN_GEYSER_SHARD] = &gFrozenGeyserShardRoutine,
    [VFX_VIRUS_DELETION] = &gVirusDeletionRoutine,
    [VFX_ICEBALL_PARTICLE] = &gIceballParticleRoutine,
    [VFX_TRETISTA] = &gTretistaVFXRoutine,
    [VFX_ANUBIS] = &gAnubisVFXRoutine,
    [VFX_ELF_PARTICLE] = &gElfParticleRoutine,
    [VFX_PAQUA_MOD] = &gPAquaModVFXRoutine,
    [VFX_CUBIT] = &gCubitVFXRoutine,
    [VFX_LOCOMO_IF_DEBRIS] = &gLocomoIFDebrisRoutine,
    [VFX_COPYX_AURA] = &gCopyXAuraRoutine,
    [VFX_COPYX_ICE_PTCL] = &gCopyXIcePtclRoutine,
    [VFX_ICICLE_PARTICLE] = &gIcicleParticleRoutine,
    [VFX_COPYX_GLOW] = &gCopyXGlowRoutine,
    [VFX_COPYX_LASER_PTCL] = &gCopyXLaserPtclRoutine,
    [VFX_BLIZZACK] = &gBlizzackVFXRoutine,
    [VFX_OMEGA1G] = &gOmega1gVFXRoutine,
    [VFX_PBOMBER_DEBRIS] = &gPBomberDebrisRoutine,
    [VFX_CAPSULE_CANNON_DEBRIS] = &gCapsuleCannonDebrisRoutine,
    [VFX_MOTHJIRO] = &gMothjiroVFXRoutine,
    [VFX_METTAUR_PROPELLER_DEBRIS] = &gMettaurPropellerDebrisRoutine,
    [VFX_CARRYBEE_G_DEBRIS] = &gCarrybeeGDebrisRoutine,
    [VFX_OMEGA_ZERO] = &gOmegaZeroVFXRoutine,
    [VFX_DEATHLOCK_DEBRIS] = &gDeathlockDebrisRoutine,
    [VFX_CLAVEKER_DEBRIS] = &gClavekerDebrisRoutine,
    [VFX_PETATRIA_DEBRIS] = &gPetatriaDebrisRoutine,
    [VFX_PHANTOM_BURST] = &gPhantomBurstRoutine,
    [VFX_OMEGA_ZX] = &gOmegaZXVFXRoutine,
    [VFX_ACTOR] = &gActorVFXRoutine,
    [VFX_MISSION_SELECT] = &gMissionSelectRoutine,
    [VFX_SHELLCRAWLER_DEBRIS] = &gShellcrawlerDebrisRoutine,
    [VFX_CANNON_HOPPER_DEBRIS] = &gCannonHopperDebrisRoutine,
    [VFX_CS_ELF] = &gCyberSpaceElfRoutine,
    [VFX_CATTATANK_DEBRIS] = &gCattatankDebrisRoutine,
    [VFX_BOSS_EXPLOSION] = &gBossExplosionRoutine,
    [VFX_MINIGAME] = &gMinigameVFXRoutine,
    [VFX_CIEL_BONUS] = &gCielBonusRoutine,
    [VFX_CIEL_SCORE] = &gCielScoreRoutine,
    [VFX_SNOW] = &gSnowRoutine,
    [VFX_SMALL_NUMBER] = &gSmallNumberRoutine,
    [VFX_MINIGAME_MELLNET_DEBRIS] = &gMinigameMellnetDebrisRoutine,
    [VFX_EXCEED_BUSTER_NEO_WINDOW] = &gExceedBusterNeoWindowRoutine,
    [VFX_TRIPLE_LASER_WINDOW] = &gTripleLaserWindowRoutine,
};
// clang-format on
