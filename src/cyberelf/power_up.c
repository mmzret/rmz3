#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "messages.h"
#include "msg_window.h"
#include "player.h"
#include "player/zero.h"
#include "score.h"
#include "sound.h"
#include "trig.h"
#include "vfx.h"

// ゼロの体に入って強くするサイバーエルフ (アータン, モット, プチッテなど), 効果はエルフごとに PowerUpElf_Die で適用するか, 使用済みの印を別の場所が見る

typedef struct PowerUpElf {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  u8 orbitAngle;      // 0xB8
  u8 particleTimer;   // 0xB9
  u8 landingSpot;     // 0xBA, 0: 胴, 1: 足元, 2: 頭
  u8 bobPhase;        // 0xBB
  u8 waitTimer;       // 0xBC
  u8 unk_bd[3];       // 0xBD
  s32 radius;         // 0xC0
} PowerUpElf;
static_assert(sizeof(PowerUpElf) == sizeof(CyberElf));

typedef void (*PowerUpElfFunc)(PowerUpElf*);

void PowerUpElf_Init(PowerUpElf* p);
void PowerUpElf_Update(PowerUpElf* p);
void PowerUpElf_Die(PowerUpElf* p);

const ElfRoutine gPowerUpElfRoutine = {
    [ENTITY_INIT] = (void*)PowerUpElf_Init,
    [ENTITY_UPDATE] = (void*)PowerUpElf_Update,
    [ENTITY_DIE] = (void*)PowerUpElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreatePowerUpElf(Player* z, u8 variant, bool8 upgraded, u8 _) {
  PowerUpElf* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_POWER_UP);
    p->player = z;
    p->work[0] = variant, p->work[1] = upgraded;
  }
  return (Entity*)p;
}

void PowerUpElf_Expand(PowerUpElf* p);
void PowerUpElf_Wait(PowerUpElf* p);
void PowerUpElf_Shrink(PowerUpElf* p);

static const PowerUpElfFunc sPowerUpElfUpdates[3] = {
    PowerUpElf_Expand,
    PowerUpElf_Wait,
    PowerUpElf_Shrink,
};  // 0x08371D88

static const u8 sLandingSpots[3] = {0, 1, 2};  // 0x08371D94, variant (POWER_UP_ELF_*) ごとの入る場所

void PowerUpElf_Init(PowerUpElf* p) {
  Player* z = p->player;
  gPause = TRUE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (ZERO_B4(z)->usingElf <= ELF_SLOPPE) {
    SetSpriteAnimation(p, CyberElf_GetMotion(0));
  } else if (ZERO_B4(z)->usingElf <= ELF_ARCHIL) {
    SetSpriteAnimation(p, CyberElf_GetMotion(1));
  } else {
    SetSpriteAnimation(p, CyberElf_GetMotion(2));
  }
  SET_FACING_2(p, (z->flags & X_FLIP) != 0);
  p->landingSpot = sLandingSpots[p->work[0]];
  p->radius = PIXEL(12);
  p->orbitAngle = 0;
  p->bobPhase = 0;
  p->particleTimer = 32;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  PowerUpElf_Update(p);
}

// ゼロの周りを半径によらず同じ速さで回りながら上下に揺れる
// 残差は d2 (r5) と q (r6) の入れ替えのみ, 宣言順, step の u16 化, a の再利用は試済
NON_MATCH void PowerUpElf_Update(PowerUpElf* p) {
#ifdef NONMATCHING_C
  s32 radius, a, b, q, d2, angle, dir, t, h;
  u16 step;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  UpdateSpriteAnimation(p);
  if ((z->body.status & BODY_STATUS_DEAD) || (z->body.hp == 0)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    return;
  }
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  (sPowerUpElfUpdates[p->mode[1]])(p);

  radius = p->radius;
  a = radius - Q8_MUL_FLOOR(radius, COS(1));
  b = Q8_MUL_FLOOR(radius, SIN(1));
  d2 = a * a + b * b;
  if (d2 != 0 && d2 < 0x100000) {
    q = 0x100000 / d2;
    if (0x100000 % d2 != 0) q++;
    step = Sqrt(q);
    angle = p->orbitAngle + step;
  } else {
    angle = p->orbitAngle + 1;
  }
  angle &= 0xFF;
  p->orbitAngle = angle;
  dir = !(p->flags & X_FLIP) ? 1 : -1;
  p->pos.x += Q8_MUL_FLOOR(SIN(angle), radius) * dir;
  p->renderPrio = (((angle + 0x40) & 0xFF) > 0x7F) ? 0x11 : 0x10;

  t = p->bobPhase + 1;
  t %= 28;
  p->bobPhase = t;
  t = (t << 8) / 28;
  h = PIXEL(10);
  if (radius < PIXEL(19)) {
    h *= radius - PIXEL(12);
    h /= PIXEL(7);
  }
  h = Q8_MUL_FLOOR(SIN(t), h);
  p->pos.y -= h;
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 0);
    p->particleTimer = 32;
  }
#else
  INCFUNC("asm/func/PowerUpElf_Update.inc");
#endif
}

// エルフを使用済みにして種類ごとの効果 (サブタンク, 残機など) と減点を適用し, 消える
void PowerUpElf_Die(PowerUpElf* p) {
  u8** flags;
  Player* z = p->player;
  gPause = FALSE;
  switch (ZERO_B4(z)->usingElf) {
    case ELF_ARTAN: {
      ZERO_B4(z)->status.fusions += 3;
      ZERO_B4(z)->status.subtankHP[2] = 0;
      MsgWin_Show(MSG_ELF_TO_SUBTANK, 0x5A);
      break;
    }
    case ELF_ZICTAN: {
      ZERO_B4(z)->status.fusions += 3;
      ZERO_B4(z)->status.subtankHP[3] = 0;
      MsgWin_Show(MSG_ELF_TO_SUBTANK, 0x5A);
      break;
    }
    case ELF_MOTT:
    case ELF_DOTT: {
      ZERO_B4(z)->status.fusions += 5;
      PlaySound(SE_NOTIFICATION);
      if ((gScore.total)->extraLife < 9) {
        (gScore.total)->extraLife++;
        if ((gScore.total)->extraLife < 9) {
          (gScore.total)->extraLife++;
          if ((gScore.total)->extraLife < 9) (gScore.total)->extraLife++;
        }
      }
      if (p->work[1] != 0) {
        if ((gScore.total)->extraLife < 9) {
          (gScore.total)->extraLife++;
          if ((gScore.total)->extraLife < 9) (gScore.total)->extraLife++;
        }
      }
      break;
    }
    case ELF_PUTITE: {
      ZERO_B4(z)->status.fusions += 5;
      break;
    }
    case ELF_BALETTE:
    case ELF_MAYA:
    case ELF_KWAPPA:
    case ELF_GAMBUL:
    case ELF_COTTUS:
    case ELF_MALTHAS: {
      ZERO_B4(z)->status.fusions += 3;
      break;
    }
    case ELF_CLOKKLE: {
      break;
    }
  }
  if ((gScore.total)->fusionCount < 99) (gScore.total)->fusionCount++;
  flags = &gElfFlags;
  (*flags)[ZERO_B4(z)->usingElf] |= ELF_FLAG_USED;
  p->spr.oam.priority = 2;
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// 回る半径を広げていき, 最大になったら次の段階に進む
void PowerUpElf_Expand(PowerUpElf* p) {
  p->radius += PIXEL(0.1875);
  if (p->radius >= PIXEL(40)) {
    p->radius = PIXEL(40);
    p->waitTimer = 1;
    p->mode[1]++;
  }
}

void PowerUpElf_Wait(PowerUpElf* p) {
  u32 t = p->waitTimer - 1;
  p->waitTimer = t;
  if (t == 0) p->mode[1]++;
}

// 回る半径を縮めながらゼロの体の決まった位置へ寄っていき, 縮みきったら消える
void PowerUpElf_Shrink(PowerUpElf* p) {
  s32 x, y, cx, cy, k;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  p->radius -= PIXEL(0.375);
  if (p->radius <= PIXEL(12)) {
    p->radius = PIXEL(12);
    SET_ELF_ROUTINE(p, ENTITY_DIE);
  }
  if (p->landingSpot == 0) {
    x = z->pos.x + r.x;
    y = z->pos.y + r.y - PIXEL(2);
  } else if (p->landingSpot == 1) {
    x = z->pos.x + r.x;
    y = z->pos.y;
  } else {
    x = z->pos.x + r.x;
    y = z->pos.y - r.h;
  }
  cx = p->pos.x;
  x -= cx;
  cy = p->pos.y;
  y -= cy;
  k = PIXEL(40) - p->radius;
  x = x * k / PIXEL(40);
  y = y * k / PIXEL(40);
  p->pos.x = cx + x;
  p->pos.y = cy + y;
}
