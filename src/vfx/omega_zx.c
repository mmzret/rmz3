#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "random.h"
#include "trig.h"
#include "vfx.h"
#include "vm.h"

// オメガZX の演出 (目の光, エクシードバスターのチャージ, バインディングボールなど)
// Init は work[0] をそのまま mode[1] に入れる

// Entity.work[0]
enum {
  OMEGA_ZX_EYE_GLOW = 0,        // 目の光 (CM183_OMEGA_ZX_EYE_GLOW anim 0) (OmegaZX_Mode2)
  OMEGA_ZX_BUSTER_CHARGE,       // エクシードバスターのチャージの光 (CM184 anim 1), 親からの相対位置に出る (OmegaZX_X の OmegaZX_X_Kind2Mode3)
  OMEGA_ZX_BINDING_BALL_BURST,  // 爆発のような光 (CM185_OMEGA_ZX_BINDING_BALL anim 3), OmegaZX_BindingBall の最初に出る
  OMEGA_ZX_BUSTER_CHARGE_2,     // OMEGA_ZX_BUSTER_CHARGE と同じ絵で, gSineTable も使って動く版 (OmegaZX_X の OmegaZX_X_Kind2Mode7)
  OMEGA_ZX_UNUSED_4,            // 未使用, 何もしない
  OMEGA_ZX_UNUSED_5,            // 未使用
  OMEGA_ZX_UNUSED_6,            // 未使用
};
typedef struct OmegaZXVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  // props (16bytes, offset: 0x74..)
  Coords32 offset;  // 0x74, 親からのずれ, BUSTER_CHARGE_2 では y を回る半径に使う
  u8 unk_7c[4];     // 0x7C
  u16 unk_80;       // 0x80
  u16 unk_82;       // 0x82
} OmegaZXVFX;
static_assert(sizeof(OmegaZXVFX) == sizeof(VFX));

typedef void (*OmegaZXVFXFunc)(OmegaZXVFX*);

static void OmegaZXVFX_Init(OmegaZXVFX*);
static void OmegaZXVFX_Update(OmegaZXVFX*);
static void OmegaZXVFX_Die(OmegaZXVFX*);

const VFXRoutine gOmegaZXVFXRoutine = {
    [ENTITY_INIT] = (void*)OmegaZXVFX_Init,
    [ENTITY_UPDATE] = (void*)OmegaZXVFX_Update,
    [ENTITY_DIE] = (void*)OmegaZXVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmegaZXEyeGlow(Coords32* c, void* _, Entity* e) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->work[0] = OMEGA_ZX_EYE_GLOW;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = e;
  }
  return (void*)p;
}

Entity* CreateOmegaZXBusterCharge(Entity* e, Coords32* c, u8 n) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->work[0] = OMEGA_ZX_BUSTER_CHARGE, p->work[1] = n;
    UNK_COORD(p)->x = c->x, UNK_COORD(p)->y = c->y;
    p->owner = e;
  }
  return (void*)p;
}

Entity* CreateOmegaZXBindingBallBurst(Entity* q, Coords32* c, u8 n) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->work[0] = OMEGA_ZX_BINDING_BALL_BURST, p->work[1] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = q;
  }
  return (void*)p;
}

Entity* CreateOmegaZXBusterCharge2(Entity* e, Coords32* c1, Coords32* c2, u8 n) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->work[0] = OMEGA_ZX_BUSTER_CHARGE_2, p->work[1] = n;
    UNK_COORD(p)->x = c1->x, UNK_COORD(p)->y = c1->y;
    (p->offset).x = c2->x, (p->offset).y = c2->y;
    p->owner = e;
  }
  return (void*)p;
}

static OmegaZXVFX* FUN_080c4fc8(Coords32* c) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

static OmegaZXVFX* FUN_080c5018(Coords32* c, u8 n, u16 unk_80) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[1] = n;
    p->unk_80 = unk_80;
  }
  return p;
}

static OmegaZXVFX* FUN_080c5078(Coords32* c, u8 n, u16 unk_82, u16 unk_80) {
  OmegaZXVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZX);
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[1] = n;
    p->unk_82 = unk_82;
    p->unk_80 = unk_80;
  }
  return p;
}

static void OmegaZXVFX_Init(OmegaZXVFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = p->work[0];
  p->mode[2] = 0, p->mode[3] = 0;
  OmegaZXVFX_Update(p);
}

static void OmegaZXVFX_Mode0(OmegaZXVFX*);
static void OmegaZXVFX_Mode1(OmegaZXVFX*);
static void OmegaZXVFX_Mode2(OmegaZXVFX*);
static void OmegaZXVFX_Mode3(OmegaZXVFX*);
static void OmegaZXVFX_Mode4(OmegaZXVFX*);
static void OmegaZXVFX_Mode5(OmegaZXVFX*);
static void OmegaZXVFX_Mode6(OmegaZXVFX*);

static void OmegaZXVFX_Update(OmegaZXVFX* p) {
  static const OmegaZXVFXFunc sOmegaZXVFXModes[7] = {
      OmegaZXVFX_Mode0,
      OmegaZXVFX_Mode1,
      OmegaZXVFX_Mode2,
      OmegaZXVFX_Mode3,
      OmegaZXVFX_Mode4,
      OmegaZXVFX_Mode5,
      OmegaZXVFX_Mode6,
  };  // 0x0836F6F4
  (sOmegaZXVFXModes[p->mode[1]])(p);
}

static void OmegaZXVFX_Die(OmegaZXVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// オメガの目の光, スクリプトが合図している間だけ光らせる, 攻撃を受けたら 90 フレームのあいだ消す
static void OmegaZXVFX_Mode0(OmegaZXVFX* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags &= ~DISPLAY;
      p->flags |= FLIPABLE;
      (p->offset).x = 0, (p->offset).y = 0;
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(CM183_OMEGA_ZX_EYE_GLOW, 0));
      p->work[3] = 0;
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Entity* omega = p->owner;
      p->pos.x = omega->pos.x + (p->offset).x;
      p->pos.y = omega->pos.y + (p->offset).y;
      // スクリプトの合図が無いか, ほかの技の最中なら消しておく
      if (!(omega->actor->signals & (1 << 0)) || omega->mode[1] == 5 || (omega->mode[1] == 6 && omega->mode[2] <= 1)) {
        p->flags &= ~DISPLAY;
      } else if ((((HitboxEntity*)omega)->body).status & BODY_STATUS_WHITE) {
        p->work[2] = 90;
        p->flags &= ~DISPLAY;
      } else if (p->work[2] == 0 || --p->work[2] == 0) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// エクシードバスターのチャージの光, unk_coord だけずれた位置から 16 フレームで銃口へ寄りながら縮む
static void OmegaZXVFX_Mode1(OmegaZXVFX* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      Entity* parent;
      s32 x, y;
      EnableSpriteAnimation_Affine(p);
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      p->angle = 0;
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM184_OMEGA_ZX_EXCEED_BUSTER, 1));
      p->work[2] = 16;
      VELOCITY(p)->x = Q8(1);
      parent = p->owner;
      x = UNK_COORD(p)->x + PIXEL(14);
      p->pos.x = parent->pos.x + x;
      y = UNK_COORD(p)->y + PIXEL(7);
      p->pos.y = parent->pos.y + y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // 銃口の位置
      Coords32 muzzle;
      muzzle.x = (p->owner->pos).x + PIXEL(14);
      muzzle.y = (p->owner->pos).y + PIXEL(7);
      p->pos.x += Q8_MUL_FLOOR(muzzle.x - p->pos.x, Q8(0.125));
      p->pos.y += Q8_MUL_FLOOR(muzzle.y - p->pos.y, Q8(0.125));
      // d.x は大きさ, 1/8 まで縮める
      VELOCITY(p)->x += Q8_MUL_FLOOR(Q8(0.125) - VELOCITY(p)->x, Q8(0.063));
      (p->spr).mag.x = VELOCITY(p)->x;
      (p->spr).mag.y = VELOCITY(p)->x;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// バインディングボールが出るときの爆発のような光, 40 フレームのあいだ親に付いていく
static void OmegaZXVFX_Mode2(OmegaZXVFX* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      (p->offset).x = 0, (p->offset).y = 0;
      SetSpriteAnimation(p, MOTION(CM185_OMEGA_ZX_BINDING_BALL, 3));
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Entity* parent = p->owner;
      p->pos.x = parent->pos.x + (p->offset).x;
      p->pos.y = parent->pos.y + (p->offset).y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// エクシードバスターのチャージの光 (その 2), 銃口のまわりを回りながら寄っていき, 16 フレームで縮んで消える
static void OmegaZXVFX_Mode3(OmegaZXVFX* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      Entity* parent;
      s32 y;
      EnableSpriteAnimation_Affine(p);
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      p->angle = 0;
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM184_OMEGA_ZX_EXCEED_BUSTER, 1));
      p->work[2] = 16;
      VELOCITY(p)->x = Q8(1);
      UNK_COORD(p)->y = -PIXEL(54);
      parent = p->owner;
      UNK_COORD(p)->x = parent->pos.x - PIXEL(54);
      p->pos.x = UNK_COORD(p)->x + (p->offset).x;
      y = (p->offset).y + PIXEL(7);
      p->pos.y = parent->pos.y + y;
      VELOCITY(p)->y = (p->work[1] * 42) & 0xFF;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Entity* parent;
      Coords32 c;
      s32 r, y;
      UNK_COORD(p)->y += Q8_MUL_FLOOR(PIXEL(14) - UNK_COORD(p)->y, Q8(0.125));
      parent = p->owner;
      UNK_COORD(p)->x = UNK_COORD(p)->y + parent->pos.x;
      (p->offset).y += Q8_MUL_FLOOR(-(p->offset).y, Q8(0.08));
      VELOCITY(p)->y += 10;
      if (VELOCITY(p)->y > 255) {
        VELOCITY(p)->y -= 255;
      }
      // 半径 r の点 (0, r) を d.y だけ回し, 横につぶした楕円の上を回る
      c.y = r = (p->offset).y;
      c.x = Q8_MUL_FLOOR(r, SIN(VELOCITY(p)->y));
      c.y = Q8_MUL_FLOOR(r, COS(VELOCITY(p)->y));
      c.x = Q8_MUL_FLOOR(c.x, Q8(0.44));
      p->pos.x = UNK_COORD(p)->x + c.x;
      y = c.y + PIXEL(7);
      p->pos.y = parent->pos.y + y;
      // d.x は大きさ, 1/8 まで縮める
      VELOCITY(p)->x += Q8_MUL_FLOOR(Q8(0.125) - VELOCITY(p)->x, Q8(0.063));
      (p->spr).mag.x = VELOCITY(p)->x;
      (p->spr).mag.y = VELOCITY(p)->x;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void OmegaZXVFX_Mode4(OmegaZXVFX* _) {}

// 向きと大きさを半分にして, 横に減速しながら重力で落ちる (使われていない)
static void OmegaZXVFX_Mode5(OmegaZXVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->angle = p->work[3] = RANDOM(gRng) % 255;
      (p->spr).mag.x = 0x80;
      (p->spr).mag.y = 0x80;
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

// 重力で落ちながら 80 フレームで消える (使われていない)
static void OmegaZXVFX_Mode6(OmegaZXVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}
