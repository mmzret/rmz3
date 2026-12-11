#include "angle.h"
#include "cyberelf.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "vfx.h"

// 特定の雑魚敵の動きを止めるサイバーエルフ (ELF_PITAPAH, ELF_PITAPUH), サテライトエルフとして装備する
typedef struct CyberElfSeaOtter {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  Coords32 base;      // 0xB8, ゼロについていく中心の座標, 本体はこの周りを小さく回る
  u8 orbitTimer;      // 0xC0, base の周りを回る位相
  u8 particleTimer;   // 0xC1, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u16 unk_c2;         // 0xC2
} CyberElfSeaOtter;
static_assert(sizeof(CyberElfSeaOtter) == sizeof(CyberElf));

typedef void (*CyberElfSeaOtterFunc)(CyberElfSeaOtter*);

bool8 CyberElf_CheckPlayerStandStill(Player* z);
Enemy* CyberElf_FindStoppableEnemy(Coords32* c);
Coords32 CyberElf_GetEnemyTargetPoint(Entity* p);

void SeaOtterElf_Init(CyberElfSeaOtter*);
void SeaOtterElf_Update(CyberElfSeaOtter*);
void SeaOtterElf_Die(CyberElfSeaOtter*);

const ElfRoutine gSeaOtterElfRoutine = {
    [ENTITY_INIT] = (void*)SeaOtterElf_Init,
    [ENTITY_UPDATE] = (void*)SeaOtterElf_Update,
    [ENTITY_DIE] = (void*)SeaOtterElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// メニューでサテライトから外されたら消える, 止めていた敵は放す
void SeaOtterElf_MenuExit(CyberElfSeaOtter* p) {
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
  if (p->link != NULL) (p->link)->flags2 &= ~STOPPED;
}

void SeaOtterElf_Mode0(CyberElfSeaOtter* p);
void SeaOtterElf_Mode1(CyberElfSeaOtter* p);
void SeaOtterElf_Mode2(CyberElfSeaOtter* p);
static void SeaOtterElf_Mode3(CyberElfSeaOtter* p);

static const CyberElfSeaOtterFunc sSeaOtterElfUpdates[4] = {
    SeaOtterElf_Mode0,
    SeaOtterElf_Mode1,
    SeaOtterElf_Mode2,
    SeaOtterElf_Mode3,
};  // 0x08371DC0

CyberElf* CreateSeaotterElf(Player* z, u8 variant, bool8 upgraded, u8 isSatelite2) {
  CyberElfSeaOtter* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_SEA_OTTER);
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

void SeaOtterElf_Init(CyberElfSeaOtter* p) {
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
  SeaOtterElf_Update(p);
}

// ゼロについて飛ぶ, 動きを止める敵がいる間はその敵のそばへ寄る, ゼロが死んだら退場する
void SeaOtterElf_Update(CyberElfSeaOtter* p) {
  Player* z = p->player;
  s32 dx, dy, idx;
  u8 angle;
  UpdateSpriteAnimation(p);
  if (gPause) return;
  if (ZERO_B4(z)->elfMotion) {
    if (p->link != NULL) (p->link)->flags2 &= ~STOPPED;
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
  (sSeaOtterElfUpdates[p->mode[1]])(p);

  if (p->link != NULL) {
    // 止める敵の狙う位置との差を取る
    (*UNK_COORD(p)) = CyberElf_GetEnemyTargetPoint(p->link);
    dx = UNK_COORD(p)->x - (p->base).x;
    dy = UNK_COORD(p)->y - (p->base).y;
  } else if (z->flags & X_FLIP) {
    // base をずらした位置 (tx, ty) とゼロの差を取る, この差が 0 になる所 (ゼロの向きで左右が変わる斜め上) に base を寄せる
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
  if (VELOCITY(p)->x < PIXEL(0.5625)) VELOCITY(p)->x = PIXEL(0.5625);
  if (p->mode[1] == 2) {
    (p->base).x = UNK_COORD(p)->x;
    (p->base).y = UNK_COORD(p)->y;
  } else {
    (p->base).x += Q8_MUL_FLOOR(VELOCITY(p)->x, COS(angle));
    (p->base).y += Q8_MUL_FLOOR(VELOCITY(p)->x, SIN(angle));
  }

  // 敵へ向かっている間は回らない, それ以外は base の周りを小さく回る, サテライト 2 は逆回り
  if (p->mode[1] == 1) {
    p->pos.x = (p->base).x;
    p->pos.y = (p->base).y;
    p->orbitTimer = 0;
  } else {
    p->orbitTimer = (p->orbitTimer + 1) % 32;
    idx = p->orbitTimer << 3;
    if (p->work[2]) {
      p->pos.x = (p->base).x - COS(0xFF - idx) * 4;
      p->pos.y = (p->base).y - SIN(0xFF - idx) * 4;
    } else {
      p->pos.x = (p->base).x + COS(idx) * 4;
      p->pos.y = (p->base).y + SIN(idx) * 4;
    }
  }
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 2);
    p->particleTimer = 32;
  }
}

void SeaOtterElf_Die(CyberElfSeaOtter* p) {
  if (p->link != NULL) (p->link)->flags2 &= ~STOPPED;
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// しばらく待ってから, ゼロが止まっている間に動きを止める敵を探す
void SeaOtterElf_Mode0(CyberElfSeaOtter* p) {
  Player* z = p->player;
  if (p->mode[2] == 0) {
    p->mode[3] = 64;
    p->mode[2]++;
  }
  if (p->mode[3] != 0) {
    p->mode[3]--;
    return;
  }
  if (CyberElf_CheckPlayerStandStill(z)) {
    p->link = (Entity*)CyberElf_FindStoppableEnemy(&p->pos);
    if (p->link != NULL) {
      p->mode[1]++;
      p->mode[2] = 0;
    }
  }
}

// 止める敵のそばまで寄る, 敵が死ぬかゼロが動いたらやめる
void SeaOtterElf_Mode1(CyberElfSeaOtter* p) {
  Player* z = p->player;
  Entity* e = p->link;
  if (p->mode[2] == 0) p->mode[2]++;
  if ((e->mode[0] > ENTITY_UPDATE) || !CyberElf_CheckPlayerStandStill(z)) {
    p->link = NULL;
    p->mode[1] = 3, p->mode[2] = 0;
    return;
  }
  if ((-PIXEL(8) <= UNK_COORD(p)->x - p->pos.x && UNK_COORD(p)->x - p->pos.x <= PIXEL(8)) && (-PIXEL(8) <= UNK_COORD(p)->y - p->pos.y && UNK_COORD(p)->y - p->pos.y <= PIXEL(8))) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 敵の動きを 64 フレーム止める, 敵が死ぬかゼロが動いたら途中でやめる
void SeaOtterElf_Mode2(CyberElfSeaOtter* p) {
  Player* z = p->player;
  Entity* e = p->link;
  if (p->mode[2] == 0) {
    p->mode[3] = 64;
    p->mode[2]++;
  }
  if ((e->mode[0] > ENTITY_UPDATE) || !CyberElf_CheckPlayerStandStill(z)) {
    e->flags2 &= ~STOPPED;
    p->link = NULL;
    p->mode[1] = 3, p->mode[2] = 0;
    return;
  }
  if (--p->mode[3] == 0xFF) {
    e->flags2 &= ~STOPPED;
    p->link = NULL;
    p->mode[1] = 3, p->mode[2] = 0;
    return;
  }
  e->flags2 |= STOPPED;
}

static void SeaOtterElf_Mode3(CyberElfSeaOtter* p) {
  if (p->mode[2] == 0) {
    p->mode[3] = 64;
    p->mode[2]++;
  }

  if (VELOCITY(p)->x > PIXEL(0.5625)) {
    p->mode[3]--;
    if (p->mode[3] != 0xFF) {
      return;
    }
  }

  p->mode[1] = 0, p->mode[2] = 0;
}
