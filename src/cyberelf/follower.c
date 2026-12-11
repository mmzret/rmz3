#include "angle.h"
#include "cyberelf.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "progress.h"
#include "vfx.h"

typedef struct FollowerCyberElf {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  CyberElfID id_b8;   // 0xB8
  u8 particleTimer;   // 0xB9, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u8 unk_ba[6];       // 0xBA
  u8 orbitTimer;      // 0xC0, unk_coord の周りを回る位相
  bool8 isSatelite2;  // 0xC1, 2 つ目のサテライトとして装備されているか
  u16 unk_c2;         // 0xC2
} FollowerCyberElf;
static_assert(sizeof(FollowerCyberElf) == sizeof(CyberElf));

static void FollowerElf_Init(FollowerCyberElf* p);
static void FollowerElf_Update(FollowerCyberElf* p);
static void FollowerElf_Die(FollowerCyberElf* p);

const ElfRoutine gFollowerElfRoutine = {
    [ENTITY_INIT] = (void*)FollowerElf_Init,
    [ENTITY_UPDATE] = (void*)FollowerElf_Update,
    [ENTITY_DIE] = (void*)FollowerElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void FollowerElf_MenuExit(FollowerCyberElf* e) {
  Player* player = e->player;
  if (e->isSatelite2 == 0) {
    if (e->id_b8 == (ZERO_B4(player)->status).satelites[0]) {
      return;
    }
    if (ZERO_B4(player)->usingElf == ELF_BYSE) CLEAR_FLAG(gRunProgress.progress.flags, BYSE_ENABLED);
    e->flags &= ~DISPLAY;
    e->flags &= ~FLIPABLE;
    EXIT_BODY(e);
  } else {
    if (e->id_b8 == (ZERO_B4(player)->status).satelites[1]) {
      return;
    }
    if (ZERO_B4(player)->usingElf == ELF_BYSE) CLEAR_FLAG(gRunProgress.progress.flags, BYSE_ENABLED);
    e->flags &= ~DISPLAY;
    e->flags &= ~FLIPABLE;
    EXIT_BODY(e);
  }
  SET_ELF_ROUTINE(e, ENTITY_DISAPPEAR);
}

Entity* CreateFollowerElf(Player* z, u8 variant, bool8 upgraded, bool8 isSatelite2) {
  FollowerCyberElf* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_FOLLOWER);
    p->player = z;
    p->work[0] = variant;
    p->work[1] = upgraded;
    p->isSatelite2 = isSatelite2;
    if (isSatelite2 == 0) {
      p->id_b8 = (ZERO_B4(z)->status).satelites[0];
    } else {
      p->id_b8 = (ZERO_B4(z)->status).satelites[1];
    }
  }
  return (void*)p;
}

static void FollowerElf_Init(FollowerCyberElf* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SetSpriteAnimation(p, CyberElf_GetMotion(0));
  } else if (p->work[0] == 1) {
    SetSpriteAnimation(p, CyberElf_GetMotion(1));
  } else {
    SetSpriteAnimation(p, CyberElf_GetMotion(2));
  }
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, FALSE);
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  UNK_COORD(p)->x = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  p->unk_c2 = 0x200;
  p->orbitTimer = 0;
  p->particleTimer = 32;
  if (ZERO_B4(z)->usingElf == ELF_BYSE) SET_FLAG(gRunProgress.progress.flags, BYSE_ENABLED);
  FollowerElf_Update(p);
}

// ゼロについて飛ぶ, ゼロが死んだら退場する
static void FollowerElf_Update(FollowerCyberElf* p) {
  Player* z = p->player;
  s32 dx, dy, idx;
  u8 angle;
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

  // unk_coord をずらした位置 (tx, ty) とゼロの差を取る, この差が 0 になる所 (ゼロの向きで左右が変わる斜め上) に unk_coord を寄せる
  // サテライト 1 は横 13, 上 41 ピクセル, サテライト 2 は横 27, 上 19 ピクセル
  if (z->flags & X_FLIP) {
    if (p->isSatelite2) {
      s32 tx = UNK_COORD(p)->x + PIXEL(27);
      s32 ty;
      dx = z->pos.x - tx;
      ty = UNK_COORD(p)->y + PIXEL(19);
      dy = z->pos.y - ty;
    } else {
      s32 tx = UNK_COORD(p)->x + PIXEL(13);
      s32 ty;
      dx = z->pos.x - tx;
      ty = UNK_COORD(p)->y + PIXEL(41);
      dy = z->pos.y - ty;
    }
  } else {
    if (p->isSatelite2) {
      s32 tx = UNK_COORD(p)->x - PIXEL(27);
      s32 ty;
      dx = z->pos.x - tx;
      ty = UNK_COORD(p)->y + PIXEL(19);
      dy = z->pos.y - ty;
    } else {
      s32 tx = UNK_COORD(p)->x - PIXEL(13);
      s32 ty;
      dx = z->pos.x - tx;
      ty = UNK_COORD(p)->y + PIXEL(41);
      dy = z->pos.y - ty;
    }
  }

  // 遠いうちは加速して, 8 ピクセル以内に入ったら減速しながら unk_coord を近づける
  angle = CalcAngle(dx, dy);
  if (abs(dx) > abs(dy)) {
    if (abs(dx) > PIXEL(8)) {
      if (VELOCITY(p)->x < PIXEL(6)) VELOCITY(p)->x += PIXEL(0.0625);
    } else {
      if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
      VELOCITY(p)->x -= PIXEL(0.125);
    }
  } else {
    if (abs(dy) > PIXEL(8)) {
      if (VELOCITY(p)->x < PIXEL(6)) VELOCITY(p)->x += PIXEL(0.0625);
    } else {
      if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
      VELOCITY(p)->x -= PIXEL(0.125);
    }
  }
  if (VELOCITY(p)->x < PIXEL(0.5)) VELOCITY(p)->x = PIXEL(0.5);
  UNK_COORD(p)->x += Q8_MUL_FLOOR(VELOCITY(p)->x, COS(angle));
  UNK_COORD(p)->y += Q8_MUL_FLOOR(VELOCITY(p)->x, SIN(angle));

  // 本体は unk_coord の周りを小さく回る, サテライト 2 は逆回り
  p->orbitTimer = (p->orbitTimer + 1) % 32;
  idx = p->orbitTimer << 3;
  if (p->isSatelite2) {
    p->pos.x = UNK_COORD(p)->x - COS(0xFF - idx) * 4;
    p->pos.y = UNK_COORD(p)->y - SIN(0xFF - idx) * 4;
  } else {
    p->pos.x = UNK_COORD(p)->x + COS(idx) * 4;
    p->pos.y = UNK_COORD(p)->y + SIN(idx) * 4;
  }
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 2);
    p->particleTimer = 32;
  }
}

static void FollowerElf_Die(FollowerCyberElf* p) {
  Player* player = p->player;
  CreateElfParticleRing(&p->pos, 0);
  if (ZERO_B4(player)->usingElf == ELF_BYSE) CLEAR_FLAG(gRunProgress.progress.flags, BYSE_ENABLED);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}
