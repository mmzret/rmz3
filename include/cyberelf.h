#ifndef __INCLUDE_CYBERELF_H__
#define __INCLUDE_CYBERELF_H__

// サイバーエルフの Entity, 定義は src/cyberelf.c (集めた状態と育成は cyberelf_collection.h)

#include "cyberelf_id.h"
#include "entity.h"
#include "entity_macros.h"
#include "types.h"

// Entity.kind = 8(ENTITY_ELF), サイバーエルフ
struct CyberElf {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
};
static_assert(sizeof(struct CyberElf) == 196);

extern EntityHeader* gElfHeaderPtr;
extern CyberElf gElfEntities[16];

void InitElfHeader(EntityHeader* h, CyberElf* p, s16 len);

// --------------------------------------------

typedef void (*ElfFunc)(CyberElf*);
typedef ElfFunc ElfRoutine[5];
extern const ElfRoutine* const gElfFnTable[13];

typedef void (*CyberElfFunc)(CyberElf*);

#define INIT_ELF_ROUTINE(entity, entityID) INIT_RENDER_ENTITY(16, gElfFnTable, entity, entityID)
#define SET_ELF_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gElfFnTable, entity, modeID)

// --------------------------------------------

void DeleteElf(Entity* p);
void CyberElf_ForEach(ElfFunc fn);

void CyberElf_CreateSatelite(Player* z, CyberElfID id, bool8 isSatelite2);
MotionID CyberElf_GetMotion(u8 category);

Entity* CreateMaxHPElf(Player* z, u8 variant, bool8 upgraded, u8 _);
Entity* CreateNurseBElf(Player* z, u8 variant, bool8 upgraded, u8 satelite_slot);
CyberElf* CreateNurseEElf(Player* z, u8 variant, bool8 upgraded, u8 isSatelite2);
Entity* CreateFollowerElf(Player* z, u8 variant, bool8 upgraded, bool8 isSatelite1);
CyberElf* CreateSeaotterElf(Player* z, u8 variant, bool8 upgraded, u8 _);
Entity* CreateRecoverElf(Player* z, u8 variant, bool8 upgraded, u8 _);
Entity* CreateElf5(Player* z, u8 variant, bool8 upgraded, u8 _);
Entity* CreateStageEffectElf(Player* z, u8 variant, bool8 upgraded, u8 _);
Entity* CreatePowerUpElf(Player* z, u8 variant, bool8 upgraded, u8 _);
Entity* CreateShooterElf(Player* z, u8 variant, bool8 upgraded, u8 _);
CyberElf* CreateBirdElf(Player* z, u8 variant, bool8 upgraded, u8 isSatelite2);

struct FollowerCyberElf;
struct ShooterElf;
struct CyberElfBird;
struct CyberElfNurseB;
struct CyberElfNurseE;
struct CyberElfSeaOtter;

void NurseB_MenuExit(struct CyberElfNurseB*);
void NurseE_MenuExit(struct CyberElfNurseE*);
void FollowerElf_MenuExit(struct FollowerCyberElf*);
void SeaOtterElf_MenuExit(struct CyberElfSeaOtter*);
void ShooterElf_MenuExit(struct ShooterElf*);
void BirdElf_MenuExit(struct CyberElfBird*);

void* CreateElfParticle(Coords32* c, u8 priority);

#endif  // __INCLUDE_CYBERELF_H__
