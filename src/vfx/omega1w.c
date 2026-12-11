#include "boss.h"
#include "boss/omega1.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vm.h"

typedef struct Omega1wVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  Coords32 c;     // 0x74, OMEGA_BODY_GLOW, OMEGA_BODY_GLOW_LASER: owner の座標からのずれ
  u8 unk_7c[4];   // 0x7C
  MotionID m_80;  // 0x80, RUBBLE のモーション (UpdateRubble も UpdateRubbleBlink も使わず, 同じモーションを直に出す)
  u16 unk_82;     // 0x82
} Omega1wVFX;
static_assert(sizeof(Omega1wVFX) == sizeof(VFX));

typedef void (*Omega1wVFXFunc)(Omega1wVFX*);

// Omega1w の演出 (水色の丸, 体が光る演出), 末尾の 2 種類はハンマーの瓦礫
// Entity.work[0]
enum {
  OMEGA_RING = 0,         // 水色の丸, 8フレームで OMEGA_RING_DIM の動きに移る (Omega1wLaser_Mode1, Mode2)
  OMEGA_RING_DIM,         // 少し暗い水色の丸, 呼び出し側から直接は作られない
  OMEGA_BODY_GLOW,        // Omega1w の体が光る演出 (omega1w.c)
  OMEGA_BODY_GLOW_LASER,  // レーザーを撃つときの, OMEGA_BODY_GLOW より速く光る体 (Omega1w_Laser)
  RUBBLE_SPAWNER,         // 絵を持たず, Init で RUBBLE を作って 60 フレームのタイマーを回す (ハンマーの Hammer_SpawnRubble)
  RUBBLE,                 // 割れて崩れ落ちる瓦礫 (RUBBLE_SPAWNER)
};

// 瓦礫のモーションと横の初速 (の 2 倍), vfx/omega1g.c の sOmega1gRubbleMotions0 などと同じ中身で, ここでは使われていない
// この RUBBLE_SPAWNER は瓦礫を 1 つだけ決まったモーションと速さで作る, 6 つ作る Omega1gVFX からコピーしたときの残りと思われる
static MotionID sOmega1wRubbleMotions0[6] = {
    MOTION(OM012_OMEGA_RUBBLE, 2),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 1),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 1),
    MOTION(OM012_OMEGA_RUBBLE, 2),
};  // 0x080FF0C4

static MotionID sOmega1wRubbleMotions1[6] = {
    MOTION(OM012_OMEGA_RUBBLE, 1),
    MOTION(OM012_OMEGA_RUBBLE, 2),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 2),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 1),
};

static s32 sOmega1wRubbleSpeeds1[6] = {PIXEL(4), PIXEL(6), PIXEL(1), -PIXEL(4), -PIXEL(6), -PIXEL(1)};

static s32 sOmega1wRubbleSpeeds0[6] = {PIXEL(5), PIXEL(6), PIXEL(1), -PIXEL(4), -PIXEL(7), -PIXEL(1)};

static void Omega1wVFX_Init(Omega1wVFX*);
static void Omega1wVFX_Update(Omega1wVFX*);
static void Omega1wVFX_Die(Omega1wVFX*);

const VFXRoutine gOmega1wVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)Omega1wVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)Omega1wVFX_Update,
    [ENTITY_DIE] = (VFXFunc)Omega1wVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

Omega1wVFX* CreateOmega1wRing(Coords32* c, u8 n) {
  Omega1wVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1W);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateOmega1wBodyGlow(Coords32* c, u8 n, Entity* omega) {
  Omega1wVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1W);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (void*)omega;
  }
  return (Entity*)p;
}

Omega1wVFX* CreateHammerRubble(Coords32* c, u8 _) {
  Omega1wVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1W);
    p->work[0] = RUBBLE_SPAWNER;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

static void Omega1wVFX_Init(Omega1wVFX* p) {
  if (p->work[0] == OMEGA_RING) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    p->work[2] = 8;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;

  } else if (p->work[0] == OMEGA_RING_DIM) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    p->work[2] = 8;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;

  } else if (p->work[0] == OMEGA_BODY_GLOW) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    (p->c).x = 0, (p->c).y = 0;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
    p->renderPrio = 24;

  } else if (p->work[0] == OMEGA_BODY_GLOW_LASER) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    (p->c).x = 0, (p->c).y = 0;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
    p->renderPrio = 24;
    p->work[2] = 160;

  } else if (p->work[0] == RUBBLE_SPAWNER) {
    Omega1wVFX* q;

    p->work[2] = 60;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 4, p->mode[2] = 0, p->mode[3] = 0;
    q = AllocEntityLast(gVFXHeaderPtr);
    if (q != NULL) {
      INIT_VFX_ROUTINE(q, VFX_OMEGA1W);
      q->work[0] = RUBBLE;
      q->pos = p->pos;
      VELOCITY(q)->x = 0;
      q->m_80 = MOTION(OM224_RUBBLE, 0);
      VELOCITY(q)->y = 0xC0;
    }

  } else if (p->work[0] == RUBBLE) {
    EnableSpriteAnimation_Affine(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    p->work[2] = (RANDOM(gRng) & 0x7) + 60;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 5, p->mode[2] = 0, p->mode[3] = 0;
  }

  Omega1wVFX_Update(p);
}

static void Omega1wVFX_UpdateRing(Omega1wVFX*);
static void Omega1wVFX_UpdateRingDim(Omega1wVFX*);
static void Omega1wVFX_UpdateBodyGlow(Omega1wVFX*);
static void Omega1wVFX_UpdateBodyGlowLaser(Omega1wVFX*);
static void Omega1wVFX_UpdateRubbleSpawner(Omega1wVFX*);
static void Omega1wVFX_UpdateRubble(Omega1wVFX*);
static void Omega1wVFX_UpdateRubbleBlink(Omega1wVFX*);

static void Omega1wVFX_Update(Omega1wVFX* p) {
  static const Omega1wVFXFunc sOmega1wVFXModes[7] = {
      Omega1wVFX_UpdateRing,
      Omega1wVFX_UpdateRingDim,
      Omega1wVFX_UpdateBodyGlow,
      Omega1wVFX_UpdateBodyGlowLaser,
      Omega1wVFX_UpdateRubbleSpawner,
      Omega1wVFX_UpdateRubble,
      Omega1wVFX_UpdateRubbleBlink,
  };
  (sOmega1wVFXModes[p->mode[1]])(p);
}

static void Omega1wVFX_Die(Omega1wVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 8 フレーム経つと OMEGA_RING_DIM の動きに移る
static void Omega1wVFX_UpdateRing(Omega1wVFX* p) {
  if (--p->work[2] == 0) {
    p->work[2] = 8, p->mode[1] = 1, p->mode[2] = 0;
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 8 フレーム経つと消える
static void Omega1wVFX_UpdateRingDim(Omega1wVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// オメガの体に重ねて点滅する, 撃破演出に入ると隠れ, スクリプトの合図を受けると点滅に戻る
static void Omega1wVFX_UpdateBodyGlow(Omega1wVFX* p) {
  if ((p->owner)->mode[0] >= 2) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM011_OMEGA_RECOVER, 0));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = ((p->owner)->pos).x + (p->c).x;
      p->pos.y = ((p->owner)->pos).y + (p->c).y;
      if (p->work[3]++ & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if ((((HitboxEntity*)p->owner)->body).invincibleTime || (gWhitePaintFlags[(p->owner)->invincibleID >> 5] & (1 << ((p->owner)->invincibleID & 0x1F))) || ((((HitboxEntity*)p->owner)->body).status & BODY_STATUS_WHITE)) {
        p->flags &= ~DISPLAY;
      }
      if (!(((p->owner)->actor)->signals & (1 << 0))) {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if (((Omega1*)p->owner)->handSignals & (1 << 1)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      if (((Omega1*)p->owner)->handSignals & (1 << 3)) {
        p->mode[2] = 1;
      }
      break;
    }
  }
}

// オメガの体に重ねて点滅し, オメガが被ダメで白く光っている間は隠れる, オメガが倒れるか時間切れで消える
static void Omega1wVFX_UpdateBodyGlowLaser(Omega1wVFX* p) {
  if ((p->owner)->mode[0] >= 2 || --p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM011_OMEGA_RECOVER, 1));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = ((p->owner)->pos).x + (p->c).x;
      p->pos.y = ((p->owner)->pos).y + (p->c).y;
      if (p->work[3]++ & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if ((((HitboxEntity*)p->owner)->body).invincibleTime || (gWhitePaintFlags[(p->owner)->invincibleID >> 5] & (1 << ((p->owner)->invincibleID & 0x1F))) || ((((HitboxEntity*)p->owner)->body).status & BODY_STATUS_WHITE)) {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// RUBBLE を作ったあと, タイマーが切れたら消える
static void Omega1wVFX_UpdateRubbleSpawner(Omega1wVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 横に減速しながら落ち, 時間切れで点滅に移る, 向きと大きさは乱数で決めたあと 0 と等倍に戻している
static void Omega1wVFX_UpdateRubble(Omega1wVFX* p) {
  if (--p->work[2] == 0) {
    p->mode[1] = 6, p->mode[2] = 0;
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->angle = p->work[3] = RANDOM(gRng) % 255;
      (p->spr).mag.x = Q8(0.5), (p->spr).mag.y = Q8(0.5);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteAnimation(p, MOTION(OM224_RUBBLE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.05));
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// RUBBLE の時間切れのあと, 40 フレーム点滅して消える
static void Omega1wVFX_UpdateRubbleBlink(Omega1wVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM224_RUBBLE, 0));
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] > 0) {
        if (--p->work[2] == 0) SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}
