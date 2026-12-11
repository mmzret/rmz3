#include "angle.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "vfx.h"

// 援護射撃をするサテライトエルフ (ELF_BEETACK, ELF_ARCHIM など), ゼロが止まっている間 60 フレームごとに ShooterShot の弾を撃つ

typedef struct ShooterElf {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  Coords32 base;      // 0xB8, ゼロについていく中心の座標, 本体はこの周りを小さく回る
  u8 orbitTimer;      // 0xC0, base の周りを回る位相
  u8 particleTimer;   // 0xC1, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u16 unk_c2;         // 0xC2
} ShooterElf;
static_assert(sizeof(ShooterElf) == sizeof(CyberElf));

bool8 CyberElf_CheckPlayerStandStill(Player* z);
Entity* CreateShooterShot(Player* player, Entity* q, u8 kind);

static void ShooterElf_Init(ShooterElf* p);
static void ShooterElf_Update(ShooterElf* p);
static void ShooterElf_Die(ShooterElf* p);

const ElfRoutine gShooterElfRoutine = {
    [ENTITY_INIT] = (void*)ShooterElf_Init,
    [ENTITY_UPDATE] = (void*)ShooterElf_Update,
    [ENTITY_DIE] = (void*)ShooterElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080E4B88
void ShooterElf_MenuExit(ShooterElf* p) {
  Player* player = p->player;
  if (UNK_COORD(p)->x == 0) {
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

Entity* CreateShooterElf(Player* player, u8 variant, bool8 upgraded, bool8 is_satelite2) {
  ShooterElf* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_SHOOTER);
    p->player = player;
    p->work[0] = variant, p->work[1] = upgraded;
    UNK_COORD(p)->x = is_satelite2;
    if (is_satelite2 == 0) {
      p->work[3] = (ZERO_B4(player)->status).satelites[0];
    } else {
      p->work[3] = (ZERO_B4(player)->status).satelites[1];
    }
  }
  return (Entity*)p;
}

static void ShooterElf_Init(ShooterElf* p) {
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
  p->work[2] = 60;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  ShooterElf_Update(p);
}

// ゼロについて飛び, ゼロが止まっている間 60 フレームごとに弾を撃つ, ゼロが死んだら退場する
static void ShooterElf_Update(ShooterElf* p) {
  Player* z = p->player;
  s32 dx, dy, idx;
  u8 angle;
  UpdateSpriteAnimation(p);
  if (gPause) return;
  if (ZERO_B4D(z).elfMotion) {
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

  // base をずらした位置 (tx, ty) とゼロの差を取る, この差が 0 になる所 (ゼロの向きで左右が変わる斜め上) に base を寄せる
  // サテライト 1 は横 13, 上 41 ピクセル, サテライト 2 は横 27, 上 19 ピクセル (unk_coord.x はサテライト 2 かどうか)
  if (z->flags & X_FLIP) {
    if (UNK_COORD(p)->x) {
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
    if (UNK_COORD(p)->x) {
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
  if (VELOCITY(p)->x < PIXEL(0.625)) VELOCITY(p)->x = PIXEL(0.625);
  (p->base).x += Q8_MUL_FLOOR(VELOCITY(p)->x, COS(angle));
  (p->base).y += Q8_MUL_FLOOR(VELOCITY(p)->x, SIN(angle));

  // 本体は base の周りを小さく回る, サテライト 2 は逆回り
  p->orbitTimer = (p->orbitTimer + 1) % 32;
  idx = p->orbitTimer << 3;
  if (UNK_COORD(p)->x) {
    p->pos.x = (p->base).x - COS(0xFF - idx) * 4;
    p->pos.y = (p->base).y - SIN(0xFF - idx) * 4;
  } else {
    p->pos.x = (p->base).x + COS(idx) * 4;
    p->pos.y = (p->base).y + SIN(idx) * 4;
  }

  // ゼロが止まっている間, 60 フレームごとに弾を撃つ, 改造済みなら 1 つ強い弾
  if (p->work[2] != 0) {
    p->work[2]--;
  } else {
    if (CyberElf_CheckPlayerStandStill(z)) {
      CyberElfID id;
      if (UNK_COORD(p)->x == 0) {
        id = (ZERO_B4(z)->status).satelites[0];
      } else {
        id = (ZERO_B4(z)->status).satelites[1];
      }
      if (gElfFlags[id] & ELF_FLAG_UPGRADED) {
        CreateShooterShot(z, (Entity*)p, p->work[0] + 1);
      } else {
        CreateShooterShot(z, (Entity*)p, p->work[0]);
      }
    }
    p->work[2] = 60;
  }
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 2);
    p->particleTimer = 32;
  }
}

static void ShooterElf_Die(ShooterElf* p) {
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}
