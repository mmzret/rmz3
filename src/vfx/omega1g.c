#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "vfx.h"
#include "vm.h"

// Omega1g の演出, 種類 0..5 は Omega1wVFX (omega1w.c) と同じ作りで, 6 は剣が地面にぶつかって飛び散る瓦礫, 7 は剣の破片

// Entity.work[0]
enum {
  OMEGA_RING = 0,         // 水色の丸 (OM010_OMEGA_RING anim 8) (Omega1gLaser_Mode1)
  OMEGA_RING_DIM,         // 未使用, 少し暗い水色の丸 (OM010_OMEGA_RING anim 9)
  OMEGA_BODY_GLOW,        // 未使用, OM011_OMEGA_RECOVER anim 0
  OMEGA_BODY_GLOW_LASER,  // 未使用, OM011_OMEGA_RECOVER anim 1
  RUBBLE_SPAWNER,         // 未使用, 絵を持たず, Init で OM012 の絵を読み込んで RUBBLE を 6 つ作る
  RUBBLE,                 // 瓦礫 (OM012_OMEGA_RUBBLE) (RUBBLE_SPAWNER)
  OMEGA_SWORD_RUBBLE,     // 剣が地面にぶつかって飛び散る瓦礫, モーションは呼び出し側が渡す (Omega1gSword_Mode1)
  OMEGA_SWORD_DEBRIS,     // 剣の破片, モーションは呼び出し側が渡す (Omega1gSword_Death0)
};

typedef struct Omega1gVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  // props (16bytes, offset: 0x74..)
  Coords32 c;  // 0x74, OMEGA_BODY_GLOW, OMEGA_BODY_GLOW_LASER: owner の座標からのずれ
  u8 unk_7c[4];
  MotionID m_80;    // 0x80, RUBBLE, OMEGA_SWORD_RUBBLE, OMEGA_SWORD_DEBRIS のモーション
  s16 lowPriority;  // 0x82, OMEGA_SWORD_DEBRIS: 1 なら OBJ の優先度を 2 に下げる
} Omega1gVFX;
static_assert(sizeof(Omega1gVFX) == sizeof(VFX));

typedef void (*Omega1gVFXFunc)(Omega1gVFX*);

// Omega1gVFX の RUBBLE_SPAWNER が作る 6 つの瓦礫のモーションと横の初速 (の 2 倍), それぞれ 2 組から乱数で選ぶ
static MotionID sOmega1gRubbleMotions0[6] = {
    MOTION(OM012_OMEGA_RUBBLE, 2),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 1),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 1),
    MOTION(OM012_OMEGA_RUBBLE, 2),
};

static MotionID sOmega1gRubbleMotions1[6] = {
    MOTION(OM012_OMEGA_RUBBLE, 1),
    MOTION(OM012_OMEGA_RUBBLE, 2),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 2),
    MOTION(OM012_OMEGA_RUBBLE, 0),
    MOTION(OM012_OMEGA_RUBBLE, 1),
};

static s32 sOmega1gRubbleSpeeds1[6] = {PIXEL(4), PIXEL(6), PIXEL(1), -PIXEL(4), -PIXEL(6), -PIXEL(1)};

static s32 sOmega1gRubbleSpeeds0[6] = {PIXEL(5), PIXEL(6), PIXEL(1), -PIXEL(4), -PIXEL(7), -PIXEL(1)};

static const Omega1gVFXFunc sOmega1gVFXModes[9];
static const Coords32* const sOmega1gDebrisSpeeds[3];

static void Omega1gVFX_Init(Omega1gVFX*);
static void Omega1gVFX_Update(Omega1gVFX*);
static void Omega1gVFX_Die(Omega1gVFX*);

const VFXRoutine gOmega1gVFXRoutine = {
    [ENTITY_INIT] = (void*)Omega1gVFX_Init,
    [ENTITY_UPDATE] = (void*)Omega1gVFX_Update,
    [ENTITY_DIE] = (void*)Omega1gVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Omega1gVFX* CreateOmega1gRing(Coords32* c, u8 n) {
  Omega1gVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1G);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

// 0x080C1BEC
static Omega1gVFX* Unused_CreateOmega1gBodyGlow(Coords32* c, u8 n, Entity* e) {
  Omega1gVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1G);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return p;
}

static Omega1gVFX* Unused_CreateOmega1gRubble(Coords32* c) {
  Omega1gVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1G);
    p->work[0] = RUBBLE_SPAWNER;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateOmega1gSwordRubble(Coords32* c, u8 n, MotionID m) {
  Omega1gVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1G);
    p->work[0] = OMEGA_SWORD_RUBBLE;
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[1] = n;
    p->m_80 = m;
  }
  return (void*)p;
}

Omega1gVFX* CreateOmega1gSwordDebris(Coords32* c, u8 n, u16 lowPriority, MotionID m) {
  Omega1gVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA1G);
    p->work[0] = OMEGA_SWORD_DEBRIS;
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[1] = n;
    p->lowPriority = lowPriority;
    p->m_80 = m;
  }
  return p;
}

static void Omega1gVFX_Init(Omega1gVFX* p) {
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
    s32 i;
    bool32 speedSet, motionSet;
    u8 lifetime = 60;
    LOAD_OBJECT_GRAPHIC(OM012_OMEGA_RUBBLE);
    p->work[2] = lifetime;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 4, p->mode[2] = 0, p->mode[3] = 0;
    speedSet = RANDOM(gRng) & 1;
    motionSet = RANDOM(gRng) & 1;
    for (i = 0; i < 6; i++) {
      Omega1gVFX* q = AllocEntityLast(gVFXHeaderPtr);
      s32 dx;
      if (q != NULL) {
        INIT_VFX_ROUTINE(q, VFX_OMEGA1G);
        q->work[0] = RUBBLE;
        q->pos = p->pos;
        if (speedSet == 0) {
          VELOCITY(q)->x = sOmega1gRubbleSpeeds0[i] >> 1;
        } else {
          VELOCITY(q)->x = sOmega1gRubbleSpeeds1[i] >> 1;
        }
        dx = VELOCITY(q)->x - 32;
        VELOCITY(q)->x = dx + (RANDOM(gRng) & 0x3F);
        if (motionSet == 0) {
          q->m_80 = sOmega1gRubbleMotions0[i];
        } else {
          q->m_80 = sOmega1gRubbleMotions1[i];
        }
        VELOCITY(q)->y = (RANDOM(gRng) & 0x1FF) + 0x80;
      }
    }

  } else if (p->work[0] == RUBBLE) {
    EnableSpriteAnimation_Affine(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    p->work[2] = (RANDOM(gRng) & 0x7) + 60;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 5, p->mode[2] = 0, p->mode[3] = 0;

  } else if (p->work[0] == OMEGA_SWORD_RUBBLE) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 7, p->mode[2] = 0, p->mode[3] = 0;
    p->spr.oam.priority = 2;

  } else if (p->work[0] == OMEGA_SWORD_DEBRIS) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 8, p->mode[2] = 0, p->mode[3] = 0;
    if (p->lowPriority == 1) p->spr.oam.priority = 2;
  }

  Omega1gVFX_Update(p);
}

static void Omega1gVFX_Update(Omega1gVFX* p) { (sOmega1gVFXModes[p->mode[1]])(p); }

static void Omega1gVFX_Die(Omega1gVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 8 フレーム経つと OMEGA_RING_DIM の動きに移る
static void Omega1gVFX_UpdateRing(Omega1gVFX* p) {
  p->work[2]--;
  if (p->work[2] == 0) {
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
static void Omega1gVFX_UpdateRingDim(Omega1gVFX* p) {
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

// オメガの体に重ねて点滅し, 被ダメで白く光っている間とスクリプトの合図が消えている間は隠れる, オメガが倒れると消える
static void Omega1gVFX_UpdateBodyGlow(Omega1gVFX* p) {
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
      break;
    }
  }
}

// オメガの体に重ねて点滅し, オメガが被ダメで白く光っている間は隠れる, オメガが倒れるか時間切れで消える
static void Omega1gVFX_UpdateBodyGlowLaser(Omega1gVFX* p) {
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
static void Omega1gVFX_UpdateRubbleSpawner(Omega1gVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 向きをばらばらにして横に減速しながら落ち, 時間切れで点滅に移る
static void Omega1gVFX_UpdateRubble(Omega1gVFX* p) {
  if (--p->work[2] == 0) {
    p->mode[1] = 6, p->mode[2] = 0;
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->angle = p->work[3] = RANDOM(gRng) % 255;
      (p->spr).mag.x = 0x80;
      (p->spr).mag.y = 0x80;
      if (p->m_80 == MOTION(OM012_OMEGA_RUBBLE, 2)) {
        if (RANDOM(gRng) & 1) {
          SetSpriteAnimation(p, MOTION(OM012_OMEGA_RUBBLE, 0));
        } else {
          SetSpriteAnimation(p, MOTION(OM012_OMEGA_RUBBLE, 1));
        }
      } else {
        SetSpriteAnimation(p, p->m_80);
      }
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

// RUBBLE の時間切れのあと, m_80 の絵で 40 フレーム点滅して消える
static void Omega1gVFX_UpdateRubbleBlink(Omega1gVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, p->m_80);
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

// 跳ね上がって落ち, 80 フレームで消える
static void Omega1gVFX_UpdateSwordRubble(Omega1gVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sOmega1gDebrisSpeeds[p->m_80 % 3];
      s32 dx;
      VELOCITY(p)->y = speeds[p->work[1]].y - (RANDOM(gRng) & 0x1F);
      dx = speeds[p->work[1]].x - 32;
      VELOCITY(p)->x = dx + (RANDOM(gRng) & 0x3F);
      SetSpriteAnimation(p, p->m_80);
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// UpdateSwordRubble と同じ動き
static void Omega1gVFX_UpdateSwordDebris(Omega1gVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sOmega1gDebrisSpeeds[p->m_80 % 3];
      s32 dx;
      VELOCITY(p)->y = speeds[p->work[1]].y - (RANDOM(gRng) & 0x1F);
      dx = speeds[p->work[1]].x - 32;
      VELOCITY(p)->x = dx + (RANDOM(gRng) & 0x3F);
      SetSpriteAnimation(p, p->m_80);
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const Omega1gVFXFunc sOmega1gVFXModes[9] = {
    Omega1gVFX_UpdateRing,
    Omega1gVFX_UpdateRingDim,
    Omega1gVFX_UpdateBodyGlow,
    Omega1gVFX_UpdateBodyGlowLaser,
    Omega1gVFX_UpdateRubbleSpawner,
    Omega1gVFX_UpdateRubble,
    Omega1gVFX_UpdateRubbleBlink,
    Omega1gVFX_UpdateSwordRubble,
    Omega1gVFX_UpdateSwordDebris,
};

// 瓦礫と破片の初速, モーションごとに 4 通りあり, Create 側の n で選ぶ
// clang-format off
static const Coords32 sOmega1gDebrisSpeedRows[3][4] = {
    {{PIXEL(2.75), -PIXEL(3)}, {-PIXEL(2.125), -PIXEL(2.375)}, {-PIXEL(2.125), -PIXEL(3)}, {PIXEL(2.75), -PIXEL(2.375)}},
    {{-PIXEL(1), -PIXEL(1.9375)}, {-PIXEL(2), -PIXEL(2.5)}, {PIXEL(1.375), -PIXEL(1.9375)}, {PIXEL(2.375), -PIXEL(2.5)}},
    {{-PIXEL(0.6875), -PIXEL(3.25)}, {PIXEL(1.125), -PIXEL(2.625)}, {PIXEL(1.125), -PIXEL(3.25)}, {-PIXEL(0.6875), -PIXEL(2.625)}},
};
// clang-format on

static const Coords32* const sOmega1gDebrisSpeeds[3] = {
    sOmega1gDebrisSpeedRows[0],
    sOmega1gDebrisSpeedRows[1],
    sOmega1gDebrisSpeedRows[2],
};
