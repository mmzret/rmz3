#include "angle.h"
#include "cyberelf.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "vfx.h"

// 穴に落ちたときにゼロを浮かせて助けるサイバーエルフ (ELF_BIRAID, ELF_BIRLEAF), サテライトエルフとして装備する

typedef struct CyberElfBird {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  Coords32 base;      // 0xB8, ゼロについていく中心の座標, 本体はこの周りを小さく回る
  u8 orbitTimer;      // 0xC0, base の周りを回る位相
  u8 particleTimer;   // 0xC1, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u16 unk_c2;         // 0xC2
} CyberElfBird;
static_assert(sizeof(CyberElfBird) == sizeof(CyberElf));

typedef void (*CyberElfBirdFunc)(CyberElfBird*);

static const CyberElfBirdFunc sBirdElfUpdates[2];

void BirdElf_Init(CyberElfBird* p);
void BirdElf_Update(CyberElfBird* p);
void BirdElf_Die(CyberElfBird* p);

const ElfRoutine gBirdElfRoutine = {
    [ENTITY_INIT] = (void*)BirdElf_Init,
    [ENTITY_UPDATE] = (void*)BirdElf_Update,
    [ENTITY_DIE] = (void*)BirdElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// メニューでサテライトから外されたら消える
void BirdElf_MenuExit(CyberElfBird* p) {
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

void BirdElf_Mode0(CyberElfBird* p);
void BirdElf_Mode1(CyberElfBird* p);

static const CyberElfBirdFunc sBirdElfUpdates[2] = {
    BirdElf_Mode0,
    BirdElf_Mode1,
};

CyberElf* CreateBirdElf(Player* z, u8 variant, bool8 upgraded, u8 isSatelite2) {
  CyberElfBird* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_BIRD);
    p->player = z;
    p->work[0] = variant, p->work[1] = upgraded;
    p->work[2] = isSatelite2;
    if (isSatelite2 == 0) {
      p->work[3] = (ZERO_B4(z)->status).satelites[0];
    } else {
      p->work[3] = (ZERO_B4(z)->status).satelites[1];
    }
  }
  return (CyberElf*)p;
}

void BirdElf_Init(CyberElfBird* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(1));
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, FALSE);
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  (p->base).x = p->pos.x;
  (p->base).y = p->pos.y;
  p->unk_c2 = 0x200;
  p->orbitTimer = 0;
  p->particleTimer = 32;
  p->link = NULL;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  BirdElf_Update(p);
}

void BirdElf_Update(CyberElfBird* p) {
  Player* z = p->player;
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
  (sBirdElfUpdates[p->mode[1]])(p);
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 2);
    p->particleTimer = 32;
  }
}

void BirdElf_Die(CyberElfBird* p) {
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// ゼロについて飛ぶ, ゼロが浮いたら (ZERO_FLOAT) Mode1 へ進む
void BirdElf_Mode0(CyberElfBird* p) {
  Player* z = p->player;
  s32 dx, dy, idx;
  u8 angle;
  if (p->mode[2] == 0) {
    p->flags |= DISPLAY;
    VELOCITY(p)->x = PIXEL(1);
    p->mode[2]++;
  }
  // base をずらした位置 (tx, ty) とゼロの差を取る, この差が 0 になる所 (ゼロの向きで左右が変わる斜め上) に base を寄せる
  // サテライト 1 は横 13, 上 41 ピクセル, サテライト 2 は横 27, 上 19 ピクセル
  if (z->flags & X_FLIP) {
    if (p->work[2]) {
      s32 tx = (p->base).x + PIXEL(27);
      s32 ty;
      dx = z->pos.x - tx;
      ty = (p->base).y + PIXEL(19);
      dy = z->pos.y - ty;
    } else {
      s32 tx = (p->base).x + PIXEL(13);
      s32 ty;
      dx = z->pos.x - tx;
      ty = (p->base).y + PIXEL(41);
      dy = z->pos.y - ty;
    }
  } else {
    if (p->work[2]) {
      s32 tx = (p->base).x - PIXEL(27);
      s32 ty;
      dx = z->pos.x - tx;
      ty = (p->base).y + PIXEL(19);
      dy = z->pos.y - ty;
    } else {
      s32 tx = (p->base).x - PIXEL(13);
      s32 ty;
      dx = z->pos.x - tx;
      ty = (p->base).y + PIXEL(41);
      dy = z->pos.y - ty;
    }
  }
  // 遠いうちは加速して, 8 ピクセル以内に入ったら減速しながら base を近づける
  angle = CalcAngle(dx, dy);
  if (abs(dx) > abs(dy)) {
    if (abs(dx) > PIXEL(8)) {
      if (VELOCITY(p)->x < PIXEL(6)) VELOCITY(p)->x += PIXEL(0.5);
    } else {
      if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
      VELOCITY(p)->x -= PIXEL(0.125);
    }
  } else {
    if (abs(dy) > PIXEL(8)) {
      if (VELOCITY(p)->x < PIXEL(6)) VELOCITY(p)->x += PIXEL(0.5);
    } else {
      if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
      VELOCITY(p)->x -= PIXEL(0.125);
    }
  }
  if (VELOCITY(p)->x < PIXEL(0.75)) VELOCITY(p)->x = PIXEL(0.75);
  (p->base).x += Q8_MUL_FLOOR(VELOCITY(p)->x, COS(angle));
  (p->base).y += Q8_MUL_FLOOR(VELOCITY(p)->x, SIN(angle));
  // 本体は base の周りを小さく回る, サテライト 2 は逆回り
  p->orbitTimer = (p->orbitTimer + 1) % 32;
  idx = p->orbitTimer << 3;
  if (p->work[2]) {
    p->pos.x = (p->base).x - COS(0xFF - idx) * 4;
    p->pos.y = (p->base).y - SIN(0xFF - idx) * 4;
  } else {
    p->pos.x = (p->base).x + COS(idx) * 4;
    p->pos.y = (p->base).y + SIN(idx) * 4;
  }
  if (z->mode[1] == ZERO_FLOAT) {
    p->mode[1]++;
    p->mode[2] = 0;
  }
}

// ゼロが浮いている間, ゼロの上で 8 の字に飛ぶ, 浮いていられる時間が残り少ないと点滅する
void BirdElf_Mode1(CyberElfBird* p) {
  Player* z = p->player;
  s32 t, idx;
  if (p->mode[2] == 0) {
    p->orbitTimer = 0;
    p->mode[2]++;
  }
  (p->base).x = z->pos.x;
  (p->base).y = z->pos.y - PIXEL(32);
  t = (p->orbitTimer + 1) % 48;
  p->orbitTimer = t;
  idx = ((t % 48) << 8) / 48;
  p->pos.x = (p->base).x + SIN(idx) * 8;
  idx = ((t % 24) << 8) / 24;
  p->pos.y = (p->base).y - SIN(idx) * 8;
  if (ZERO_B4(z)->floatTimer < 60) {
    if ((ZERO_B4(z)->floatTimer & 3) < 2) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
  }
  if (z->mode[1] != ZERO_FLOAT) {
    p->mode[1] = 0, p->mode[2] = 0;
  }
}
