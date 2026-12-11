#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "stagerun.h"
#include "vfx.h"

// サイバーエルフが出すキラキラ

// Entity.work[0]
enum {
  ELF_PARTICLE_FALL = 0,  // 左右に揺れながら落ちる (CreateElfParticle)
  ELF_PARTICLE_RADIAL,    // 決めた向きへ飛ぶ (CreateElfParticleRing, CreateElfParticleBurst)
};

typedef struct CyberelfParticle {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 swayPhase;   // 0x74, 左右の揺れの位相 (0..63)
  u8 theta;       // 0x75
  u8 unk_2;       // 0x76
  bool8 fast;     // 0x77, ELF_PARTICLE_RADIAL を速く短く飛ばす
  s32 baseX;      // 0x78, 揺れの中心の x
  u8 unk_7c[8];   // 0x7C
} CyberelfParticle;
static_assert(sizeof(CyberelfParticle) == sizeof(VFX));

typedef void (*CyberelfParticleFunc)(CyberelfParticle*);

static void ElfParticle_Init(CyberelfParticle*);
static void ElfParticle_Update(CyberelfParticle*);
static void ElfParticle_Die(CyberelfParticle*);

const VFXRoutine gElfParticleRoutine = {
    [ENTITY_INIT] = (void*)ElfParticle_Init,
    [ENTITY_UPDATE] = (void*)ElfParticle_Update,
    [ENTITY_DIE] = (void*)ElfParticle_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void* CreateElfParticle(Coords32* c, u8 priority) {
  CyberelfParticle* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ELF_PARTICLE);
    p->pos = *c;
    p->work[0] = ELF_PARTICLE_FALL, p->work[1] = priority;
  }
  return p;
}

// 真上から 5 方向 (VFX の空きが少ないときは減らす) へ等間隔に粒を飛ばす
Entity* CreateElfParticleRing(Coords32* c, u8 priority) {
  CyberelfParticle* p = NULL;
  u8 i, n;
  if (gVFXHeaderPtr->remaining <= 4) {
    n = gVFXHeaderPtr->remaining - 1;
  } else {
    n = 5;
  }
  for (i = 0; i < n; i++) {
    p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ELF_PARTICLE);
      p->pos = *c;
      p->work[0] = ELF_PARTICLE_RADIAL, p->work[1] = priority;
      p->fast = FALSE;
      p->theta = (i << 8) / n - 64;
    }
  }
  return (Entity*)p;
}

// 下か上へ 3 方向 (VFX の空きが少ないときは減らす) に扇状に粒を速く飛ばす
VFX* CreateElfParticleBurst(Coords32* c, u8 priority, bool8 downward) {
  CyberelfParticle* p = NULL;
  u8 i, n;
  if (gVFXHeaderPtr->remaining <= 2) {
    n = gVFXHeaderPtr->remaining - 1;
  } else {
    n = 3;
  }
  for (i = 0; i < n; i++) {
    p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ELF_PARTICLE);
      p->pos = *c;
      p->work[0] = ELF_PARTICLE_RADIAL, p->work[1] = priority;
      p->fast = TRUE;
      if (downward) {
        p->theta = (i << 8) / n + 64 + (RANDOM(gRng) & 0x1F);
      } else {
        p->theta = (i << 8) / n + 192 + (RANDOM(gRng) & 0x1F);
      }
    }
  }
  return (VFX*)p;
}

static void ElfParticle_InitFall(CyberelfParticle*);
static void ElfParticle_InitRadial(CyberelfParticle*);

static const CyberelfParticleFunc sElfParticleInitializers[2] = {
    ElfParticle_InitFall,
    ElfParticle_InitRadial,
};

static void ElfParticle_Init(CyberelfParticle* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM147_CYBERELF_PARTICLE, 0));
  SET_FACING(p, RANDOM(gRng) & 1);
  SET_YFLIP(p, RANDOM(gRng) & 1);
  p->spr.oam.priority = p->work[1];
  if (p->work[1] == 1) {
    p->renderPrio = 30;
  }
  p->work[3] = p->work[2] = 10;
  (sElfParticleInitializers[p->work[0]])(p);
  p->unk_2 = RANDOM(gRng);
  SET_FACING(p, RANDOM(gRng) & 1);
  SET_YFLIP(p, RANDOM(gRng) & 1);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ElfParticle_Update(p);
}

static void ElfParticle_Sway(CyberelfParticle*);
static void nop_080c0258(CyberelfParticle*);

static const CyberelfParticleFunc sElfParticleUpdates[2] = {
    ElfParticle_Sway,
    nop_080c0258,
};

static void ElfParticle_Update(CyberelfParticle* p) {
  UpdateSpriteAnimation(p);
  (sElfParticleUpdates[p->work[0]])(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->x += UNK_COORD(p)->x;
  VELOCITY(p)->y += UNK_COORD(p)->y;
  p->flags |= DISPLAY;
  if (--p->work[3] == 0xFF) {
    p->work[2]--;
    p->work[3] = p->work[2];
    if (p->work[2] <= 7) {
      p->flags &= ~DISPLAY;
    }
  }
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32) || p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    ElfParticle_Die(p);
  }
}

static void ElfParticle_Die(CyberelfParticle* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void ElfParticle_InitFall(CyberelfParticle* p) {
  VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
  UNK_COORD(p)->x = 0, UNK_COORD(p)->y = 4;
  p->baseX = p->pos.x;
  p->swayPhase = (RANDOM(gRng) & 1) * 32;
}

static void ElfParticle_InitRadial(CyberelfParticle* p) {
  if (p->fast) {
    p->work[3] = p->work[2] = 6;
    VELOCITY(p)->x = (COS(p->theta) * 3) >> 2;
    VELOCITY(p)->y = (SIN(p->theta) * 3) >> 2;
  } else {
    VELOCITY(p)->x = (s16)(COS(p->theta) * 1) >> 2;
    VELOCITY(p)->y = (s16)(SIN(p->theta) * 1) >> 2;
  }
  UNK_COORD(p)->x = 0, UNK_COORD(p)->y = 1;
}

// baseX を中心に左右に揺れる, 1 周は 64 フレーム
static void ElfParticle_Sway(CyberelfParticle* p) {
  s32 phase = p->swayPhase;
  p->pos.x = p->baseX + SIN(phase * 4) * 2;
  phase = p->swayPhase;
  p->swayPhase = (phase + 1) % 64;
}

static void nop_080c0258(CyberelfParticle* _) {}
