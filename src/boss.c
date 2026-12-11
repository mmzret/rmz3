#include "boss.h"

#include "entity_system.h"
#include "global.h"
#include "hitbox.h"
#include "weapon.h"

EntityHeader* gBossHeaderPtr;  // 0x020302A4

extern const BossRoutine gMegamilpaRoutine;
extern const BossRoutine gOmegaWhiteRoutine;
extern const BossRoutine gBlazinRoutine;
extern const BossRoutine gChildreRoutine;
extern const BossRoutine gWormerRoutine;
extern const BossRoutine gVolteelRoutine;
extern const BossRoutine gBabyElfRoutine;
extern const BossRoutine gDeathtanzRoutine;
extern const BossRoutine gHellbatRoutine;
extern const BossRoutine gBeeServerRoutine;
extern const BossRoutine gTretistaRoutine;
extern const BossRoutine gAnubisRoutine;
extern const BossRoutine gPantheonAquaModRoutine;
extern const BossRoutine gCubitRoutine;
extern const BossRoutine gLocomoIFRoutine;
extern const BossRoutine gCopyXRoutine;
extern const BossRoutine gGlacierleRoutine;
extern const BossRoutine gBlizzackRoutine;
extern const BossRoutine gOmegaGoldRoutine;
extern const BossRoutine gHanumachineRoutine;
extern const BossRoutine gOmegaZeroRoutine;
extern const BossRoutine gPhantomBossRoutine;
extern const BossRoutine gOmegaZXRoutine;
extern const BossRoutine gReactorCoreRoutine;
extern const BossRoutine gSpearookRoutine;

// clang-format off
const BossRoutine* const gBossFnTable[BOSS_ENTITY_COUNT] = {
    [BOSS_MEGAMILPA] =          &gMegamilpaRoutine,
    [BOSS_OMEGA1W] =            &gOmegaWhiteRoutine,
    [BOSS_BLAZIN] =             &gBlazinRoutine,
    [BOSS_CHILDRE] =            &gChildreRoutine,
    [BOSS_WORMER] =             &gWormerRoutine,
    [BOSS_VOLTEEL] =            &gVolteelRoutine,
    [BOSS_BABY_ELF] =           &gBabyElfRoutine,
    [BOSS_DEATHTANZ] =          &gDeathtanzRoutine,
    [BOSS_HELLBAT] =            &gHellbatRoutine,
    [BOSS_BEE_SERVER] =         &gBeeServerRoutine,
    [BOSS_TRETISTA] =           &gTretistaRoutine,
    [BOSS_ANUBIS] =             &gAnubisRoutine,
    [BOSS_PANTHEON_AQUA_MOD] =  &gPantheonAquaModRoutine,
    [BOSS_CUBIT] =              &gCubitRoutine,
    [BOSS_LOCOMO_IF] =          &gLocomoIFRoutine,
    [BOSS_COPY_X] =             &gCopyXRoutine,
    [BOSS_GLACIERLE] =          &gGlacierleRoutine,
    [BOSS_BLIZZACK] =           &gBlizzackRoutine,
    [BOSS_OMEGA1G] =            &gOmegaGoldRoutine,
    [BOSS_HANUMACHINE] =        &gHanumachineRoutine,
    [BOSS_OMEGA_ZERO] =         &gOmegaZeroRoutine,
    [BOSS_PHANTOM] =            &gPhantomBossRoutine,
    [BOSS_OMEGA_ZX] =           &gOmegaZXRoutine,
    [BOSS_REACTOR_CORE] =       &gReactorCoreRoutine,
    [BOSS_SPEAROOK] =           &gSpearookRoutine,
};
// clang-format on

void InitBossHeader(EntityHeader* h, Boss* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_BOSS, (void*)p, sizeof(Boss), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gBossHeaderPtr = h;
}

void DeleteBoss(Entity* p) {
  p->flags &= ~DISPLAY;
  SET_BOSS_ROUTINE(p, ENTITY_EXIT);
}

static Entity* unused_0803d120(Entity* p) {
  Entity* w = GetNearestEntity(gWeaponHeaderPtr, &p->pos);
  if (w == NULL) return NULL;
  return w;
}

static Coords32* unused_0803d13c(Entity* p) {
  Entity* w = GetNearestEntity(gWeaponHeaderPtr, &p->pos);
  if (w != NULL) return &w->pos;
  return NULL;
}

void ResetBossBody(Boss* p, const HitboxDef* defs, s16 hp) {
  p->flags |= HAS_HITBOX;
  Hitbox_InitBodyWithOwner(&p->body, defs, hp, p, &p->pos);
}
