#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "score.h"

// ナース B (CYBERELF_NURSE_B, ELF_MAILLA, ELF_MIULLA) がゼロの周りに張る当たり判定, 当たったエネルギー弾を消して HP の回復量に変える
// owner はナース B, link はゼロ

typedef struct {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[16];      // 0xB4
} NurseBBarrier;
static_assert(sizeof(NurseBBarrier) == sizeof(CyberElf));

static void NurseBBarrier_Init(NurseBBarrier* p);
void NurseBBarrier_Update(NurseBBarrier* p);
void NurseBBarrier_Die(NurseBBarrier* p);

const ElfRoutine gNurseBBarrierRoutine = {
    [ENTITY_INIT] = (void*)NurseBBarrier_Init,
    [ENTITY_UPDATE] = (void*)NurseBBarrier_Update,
    [ENTITY_DIE] = (void*)NurseBBarrier_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateNurseBBarrier(Entity* nurse_b, Entity* z) {
  NurseBBarrier* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_NURSE_B_BARRIER);
    p->owner = nurse_b;
    p->link = z;
    p->work[0] = 0, p->work[1] = nurse_b->work[1];
  }
  return (Entity*)p;
}

static const HitboxDef sNurseBBarrierHitboxDefs[];
void NurseBBarrier_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void NurseBBarrier_Init(NurseBBarrier* p) {
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  INIT_BODY(p, sNurseBBarrierHitboxDefs, 1, NurseBBarrier_OnHit);
  p->work[2] = 0;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  NurseBBarrier_Update(p);
}

static const HitboxDef sNurseBBarrierHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 255,
     attr : {atk : {flags : ATKFLAG_CANCEL}},
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-1), PIXEL(-14), PIXEL(52), PIXEL(50)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(-1), PIXEL(-14), PIXEL(52), PIXEL(50)},
     },
};  // 0x08371CF0

// ゼロについて回り, 吸収したエネルギー弾の分 (work[2]) を HP の回復量に足す, ナース B が消えるかゼロが死んだら消える
void NurseBBarrier_Update(NurseBBarrier* p) {
  Player* z = (Player*)p->link;
  if (((p->owner)->mode[0] > ENTITY_UPDATE) || (z->body.hp == 0)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    NurseBBarrier_Die(p);
    return;
  }
  p->pos = z->pos;
  if (!(z->body.status & BODY_STATUS_DEAD) && (z->body.hp != 0) && (p->work[2] != 0)) {
    gLifeRecoverAmount += p->work[2] * 4;
    p->work[2] = 0;
  }
}

void NurseBBarrier_Die(NurseBBarrier* p) {
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// エネルギー弾 (ID 0 の弾) を打ち消したら, 回復する量をためる (改造済みなら 2 倍), 被ダメージとしても数える
void NurseBBarrier_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  NurseBBarrier* p = (NurseBBarrier*)body->owner;
  Entity* q = (Entity*)body->opponent->owner;
  Entity* nurse = p->owner;
  Player* z = (Player*)p->link;
  if (!(z->body.status & BODY_STATUS_DEAD) && (z->body.hp != 0) && (body->hitStatus & BODY_STATUS_CANCELING) && (q->kind == ENTITY_PROJECTILE)) {
    if (q->id == 0) {
      CyberElfID id;
      if (nurse->work[2] == 0) {
        id = (ZERO_B4(z)->status).satelites[0];
      } else {
        id = (ZERO_B4(z)->status).satelites[1];
      }
      if (gElfFlags[id] & ELF_FLAG_UPGRADED) {
        p->work[2] += 2;
      } else {
        p->work[2] += 1;
      }
      MissionScore_AddDamage(2);
    }
  }
}
