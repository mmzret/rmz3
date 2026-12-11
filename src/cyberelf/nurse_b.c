#include "cyberelf.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "vfx.h"

// エネルギー弾を HP の回復に変えるサイバーエルフ (ELF_MAILLA, ELF_MIULLA), サテライトエルフとして装備する, 弾を吸う当たり判定は NurseBBarrier
typedef struct CyberElfNurseB {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  u8 orbitTimer;      // 0xB8, ゼロの周りを回る位相 (0..15), サテライト 1 は 8 から始めて半周ずらす
  u8 particleTimer;   // 0xB9, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u8 moveAngle;       // 0xBA, offset を動かす向き
  u8 unk_bb;          // 0xBB
  Coords32 offset;    // 0xBC, unk_coord からのずれ, 目標の位置に向かって動かす
} CyberElfNurseB;
static_assert(sizeof(CyberElfNurseB) == sizeof(CyberElf));

typedef void (*CyberElfNurseBFunc)(CyberElfNurseB*);

Entity* CreateNurseBBarrier(Entity* nurse_b, Entity* z);
bool8 CyberElf_MoveOffsetToward(Coords32* offset, Coords32* base, Coords32* target, u8* angle, s16 speed);

void NurseB_Init(CyberElfNurseB*);
void NurseB_Update(CyberElfNurseB*);
void NurseB_Die(CyberElfNurseB*);

const ElfRoutine gNurseBRoutine = {
    [ENTITY_INIT] = (void*)NurseB_Init,
    [ENTITY_UPDATE] = (void*)NurseB_Update,
    [ENTITY_DIE] = (void*)NurseB_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// メニューでサテライトから外されたら消える
void NurseB_MenuExit(CyberElfNurseB* p) {
  Player* player = p->player;
  if (p->work[2] == 0) {
    if (p->work[3] == (ZERO_B4(player)->status).satelites[0]) {
      return;
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
  } else {
    if (p->work[3] == (ZERO_B4(player)->status).satelites[1]) {
      return;
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
  }
  SET_ELF_ROUTINE(p, ENTITY_DISAPPEAR);
}

Entity* CreateNurseBElf(Player* z, u8 variant, bool8 upgraded, u8 satelite_slot) {
  CyberElfNurseB* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_NURSE_B);
    p->player = z;
    p->work[0] = variant, p->work[1] = upgraded, p->work[2] = satelite_slot;
    if (satelite_slot == 0) {
      p->work[3] = (ZERO_B4(z)->status).satelites[0];
    } else {
      p->work[3] = (ZERO_B4(z)->status).satelites[1];
    }
  }
  return (Entity*)p;
}

void NurseB_Mode0(CyberElfNurseB* p);
void NurseB_Mode1(CyberElfNurseB* p);
void NurseB_Mode2(CyberElfNurseB* p);
void NurseB_Mode1(CyberElfNurseB* p);

const CyberElfNurseBFunc sNurseBUpdates[4] = {
    NurseB_Mode0,
    NurseB_Mode1,
    NurseB_Mode2,
    NurseB_Mode1,
};

void NurseB_Init(CyberElfNurseB* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(0));
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, FALSE);
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  (&p->offset)->x = 0;
  (&p->offset)->y = 0;
  if (p->work[2]) {
    p->orbitTimer = 0;
  } else {
    p->orbitTimer = 8;
  }
  p->particleTimer = 32;
  CreateNurseBBarrier((Entity*)p, (Entity*)z);
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  NurseB_Update(p);
}

// ゼロについて体の周りを回る, ゼロが死んだら退場する
void NurseB_Update(CyberElfNurseB* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  s32 t, dx;
  UpdateSpriteAnimation(p);
  if (gPause) return;
  if (ZERO_B4(z)->elfMotion) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ELF_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if ((z->body.status & BODY_STATUS_DEAD) || (z->body.hp == 0)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    return;
  }
  UNK_COORD(p)->x = z->pos.x + r.x;
  UNK_COORD(p)->y = z->pos.y + r.y;
  (sNurseBUpdates[p->mode[1]])(p);

  // ゼロの体の周りを回る, 奥側にいる間はゼロより先に描く
  t = p->orbitTimer;
  t++;
  t %= 16;
  p->orbitTimer = t;
  t <<= 4;
  dx = SIN(t) * 16;
  p->pos.x = (&p->offset)->x + dx + UNK_COORD(p)->x;
  p->pos.y = (&p->offset)->y + UNK_COORD(p)->y;
  p->renderPrio = (((t + 0x40) & 0xFF) > 0x7F) ? 0x11 : 0x10;
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 2);
    p->particleTimer = 32;
  }
}

void NurseB_Die(CyberElfNurseB* p) {
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// ゼロの座標へ向かい, 着いたら次の目標へ進む (Mode0 → 1 → 2 → 3 → 0 と巡る)
void NurseB_Mode0(CyberElfNurseB* p) {
  Coords32 target;
  bool8 arrived;
  Player* z = p->player;
  target.x = z->pos.x;
  target.y = z->pos.y;
  if (p->work[2]) {
    arrived = CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(1.5));
  } else {
    arrived = CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(0.75));
  }
  if (arrived) p->mode[1] = (p->mode[1] + 1) & 3;
}

// ゼロの当たり判定の上端へ向かい, 着いたら次の目標へ進む (Mode3 も同じ)
void NurseB_Mode1(CyberElfNurseB* p) {
  Coords32 target;
  bool8 arrived;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  target.x = z->pos.x;
  target.y = z->pos.y + r.y;
  if (p->work[2]) {
    arrived = CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(1.5));
  } else {
    arrived = CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(0.75));
  }
  if (arrived) p->mode[1] = (p->mode[1] + 1) & 3;
}

// ゼロの座標から当たり判定の高さだけ上へ向かい, 着いたら次の目標へ進む
void NurseB_Mode2(CyberElfNurseB* p) {
  Coords32 target;
  bool8 arrived;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  target.x = z->pos.x;
  target.y = z->pos.y - r.h;
  if (p->work[2]) {
    arrived = CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(1.5));
  } else {
    arrived = CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(0.75));
  }
  if (arrived) p->mode[1] = (p->mode[1] + 1) & 3;
}
