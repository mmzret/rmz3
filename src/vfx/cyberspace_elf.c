#include "cyberelf.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// ゼロがサイバー空間に入った時にゼロの周りを飛ぶエルフ

// Entity.work[1]
enum {
  CS_ELF_ORBIT_RIGHT = 0,  // 右へ回り始める
  CS_ELF_ORBIT_LEFT,       // 左へ回り始める
  CS_ELF_ORBIT_RIGHT_2,    // 未使用, 横幅が狭く上下の揺れが逆で倍の CS_ELF_ORBIT_RIGHT
  CS_ELF_ORBIT_LEFT_2,     // 未使用, 同じく CS_ELF_ORBIT_LEFT の変形
};

typedef struct CyberSpaceElf {
  ENTITY_HDR;       // 0x00
  ENTITY_SPRITE;    // 0x28
  Coords32 center;  // 0x74, 回る中心 (ゼロの 18 ピクセル上)
  u8 unk_7c[8];     // 0x7C
} CyberSpaceElf;
static_assert(sizeof(CyberSpaceElf) == sizeof(VFX));

VFX* CreateElfParticleBurst(Coords32*, u8, bool8);

static void CyberSpaceElf_Init(CyberSpaceElf*);
static void CyberSpaceElf_Update(CyberSpaceElf*);
static void CyberSpaceElf_Die(CyberSpaceElf*);

const VFXRoutine gCyberSpaceElfRoutine = {
    [ENTITY_INIT] = (void*)CyberSpaceElf_Init,
    [ENTITY_UPDATE] = (void*)CyberSpaceElf_Update,
    [ENTITY_DIE] = (void*)CyberSpaceElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCyberSpaceElf(Coords32* c, u8 category, u8 orbit) {
  CyberSpaceElf* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CS_ELF);
    p->pos = *c;
    p->work[0] = category, p->work[1] = orbit;
  }
}

static void CyberSpaceElf_Init(CyberSpaceElf* p) {
  s32 y;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(p->work[0]));
  SET_FACING(p, FALSE);
  y = p->pos.y - PIXEL(18);
  p->pos.y = y;
  (p->center).x = p->pos.x;
  (p->center).y = y;
  p->work[2] = 0;
  p->work[3] = 0x80;
  CyberSpaceElf_Update(p);
}

// 中心の周りを 32 フレームで 1 周し, 1 周したら音を鳴らして消える
static void CyberSpaceElf_Update(CyberSpaceElf* p) {
  UpdateSpriteAnimation(p);
  switch (p->work[1]) {
    case CS_ELF_ORBIT_RIGHT: {
      p->pos.x = (p->center).x + SIN(p->work[2]) * 32;
      p->pos.y = (p->center).y + COS(p->work[2]) * 4 + (128 - p->work[3]) * 512;
      break;
    }
    case CS_ELF_ORBIT_LEFT: {
      p->pos.x = (p->center).x - SIN(p->work[2]) * 32;
      p->pos.y = (p->center).y + COS(p->work[2]) * 4 + (128 - p->work[3]) * 512;
      break;
    }
    case CS_ELF_ORBIT_RIGHT_2: {
      p->pos.x = (p->center).x + SIN(p->work[2]) * 24;
      p->pos.y = (p->center).y - COS(p->work[2]) * 4 - (128 - p->work[3]) * 1024;
      break;
    }
    case CS_ELF_ORBIT_LEFT_2: {
      p->pos.x = (p->center).x - SIN(p->work[2]) * 24;
      p->pos.y = (p->center).y - COS(p->work[2]) * 4 - (128 - p->work[3]) * 1024;
      break;
    }
  }
  if ((p->work[2] > 64) && (p->work[2] < 192)) {
    p->renderPrio = 17;
    p->work[3]--;
  } else {
    p->renderPrio = 15;
    p->work[3]++;
  }
  p->work[2] += 8;
  if (p->work[2] == 0) {
    PlaySound(SE_USE_ELF);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CyberSpaceElf_Die(p);
  }
}

// 消えるところに光の粒を出す
static void CyberSpaceElf_Die(CyberSpaceElf* p) {
  CreateElfParticleBurst(&p->pos, 1, p->work[1]);
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
