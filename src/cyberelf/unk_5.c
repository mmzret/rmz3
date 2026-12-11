#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "score.h"
#include "vfx.h"

typedef struct CyberElf5 {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  u8 unk_b8[12];      // 0xB8
} CyberElf5;
static_assert(sizeof(CyberElf5) == sizeof(CyberElf));

static void Elf5_Init(CyberElf5* p);
static void Elf5_Update(CyberElf5* p);
static void Elf5_Die(CyberElf5* p);

const ElfRoutine gElf5Routine = {
    [ENTITY_INIT] = (void*)Elf5_Init,
    [ENTITY_UPDATE] = (void*)Elf5_Update,
    [ENTITY_DIE] = (void*)Elf5_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateElf5(Player* player, u8 variant, bool8 upgraded, u8 _) {
  CyberElf5* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_5);
    p->player = player;
    p->work[0] = variant, p->work[1] = upgraded;
  }
  return (Entity*)p;
}

static void Elf5_Init(CyberElf5* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  gPause = TRUE;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM144_CYBERELF_NURSE, 0));
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 0;
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  Elf5_Update(p);
}

static void Elf5_Update(CyberElf5* p) {
  UpdateSpriteAnimation(p);
  SET_ELF_ROUTINE(p, ENTITY_DIE);
  Elf5_Die(p);
}

// 0x080E35A8
static void Elf5_Die(CyberElf5* p) {
  u8** flags;
  Player* z = p->player;
  gPause = FALSE;
  flags = &gElfFlags;
  (*flags)[ZERO_B4(z)->usingElf] |= ELF_FLAG_USED;
  (ZERO_B4(z)->status).fusions += 3;
  if ((gScore.total)->fusionCount < 99) (gScore.total)->fusionCount++;
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}
