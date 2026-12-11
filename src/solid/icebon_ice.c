#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "solid.h"
#include "vfx.h"
#include "world.h"

typedef struct IcebonIceCube {
  HITBOX_ENTITY_HDR;
  s32 targetY;  // 0xB4, 浮かんでいく先の y, 水面か天井に当たったところで止まる
  u8 unk_04[12];
} IcebonIceCube;
static_assert(sizeof(IcebonIceCube) == sizeof(Solid));

typedef void (*IcebonIceCubeFunc)(IcebonIceCube*);

static const u8 sIcebonIceCubeInitModes[2];
static const HitboxDef sIcebonIceCubeHitboxDefs[5];
static const MotionID sIcebonIceCubeMotions[4];
static const Rect sIcebonIceCubeSize;

void CreateIcebonIceCubeMist(s32 x, s32 y);

static void IcebonIceCube_Init(IcebonIceCube* p);
static void IcebonIceCube_Update(IcebonIceCube* p);
static void IcebonIceCube_Die(IcebonIceCube* p);

const SolidRoutine gIcebonIceCubeRoutine = {
    [ENTITY_INIT] = (void*)IcebonIceCube_Init,
    [ENTITY_UPDATE] = (void*)IcebonIceCube_Update,
    [ENTITY_DIE] = (void*)IcebonIceCube_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateIcebonIceCube(Entity* e, u8 n) {
  IcebonIceCube* p = AllocEntityFirst(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_ICEBON_ICE);
    p->pos.x = e->pos.x;
    p->pos.y = e->pos.y - PIXEL(21);
    p->work[0] = n;
    p->owner = e;
  }
}

static void IcebonIceCube_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

static void IcebonIceCube_Init(IcebonIceCube* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sIcebonIceCubeInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sIcebonIceCubeHitboxDefs[0], 8, IcebonIceCube_OnHit);
  p->targetY = p->pos.y;
  IcebonIceCube_Update(p);
}

void IcebonIceCube_PreUpdateMode0(IcebonIceCube* p);
static void IcebonIceCube_PreUpdateNop(IcebonIceCube* p);
void IcebonIceCube_PreUpdateMode3(IcebonIceCube* p);

void IcebonIceCube_Mode0(IcebonIceCube* p);
static void IcebonIceCube_Mode1(IcebonIceCube* p);
static void IcebonIceCube_Mode2(IcebonIceCube* p);
static void IcebonIceCube_Mode3(IcebonIceCube* p);
static void IcebonIceCube_Mode4(IcebonIceCube* p);
static void IcebonIceCube_Mode5(IcebonIceCube* p);

static void IcebonIceCube_Update(IcebonIceCube* p) {
  static const IcebonIceCubeFunc sIcebonIceCubePreUpdates[6] = {
      IcebonIceCube_PreUpdateMode0,
      IcebonIceCube_PreUpdateNop,
      IcebonIceCube_PreUpdateNop,
      IcebonIceCube_PreUpdateMode3,
      IcebonIceCube_PreUpdateNop,
      IcebonIceCube_PreUpdateNop,
  };

  static const IcebonIceCubeFunc sIcebonIceCubeModes[6] = {
      IcebonIceCube_Mode0,
      IcebonIceCube_Mode1,
      IcebonIceCube_Mode2,
      IcebonIceCube_Mode3,
      IcebonIceCube_Mode4,
      IcebonIceCube_Mode5,
  };

  if ((p->body).status & BODY_STATUS_DEAD) {
    p->flags2 &= ~ENTI_PHYSICS;
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    IcebonIceCube_Die(p);
    return;
  }

  (sIcebonIceCubePreUpdates[p->mode[1]])(p);
  (sIcebonIceCubeModes[p->mode[1]])(p);
}

static void IcebonIceCube_Die(IcebonIceCube* p) {
  Coords32 c;

  PlaySound(SE_ICE_BREAK);
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;

  c.x = p->pos.x;
  c.y = p->pos.y + PIXEL(16);
  FUN_080b81a0((Entity*)p, &c, (MotionID*)sIcebonIceCubeMotions, 4);
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void IcebonIceCube_PreUpdateNop(IcebonIceCube* p) {}

void IcebonIceCube_PreUpdateMode0(IcebonIceCube* p) {
  Entity* icebon = p->owner;
  if (icebon->mode[0] >= ENTITY_DISAPPEAR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (icebon->mode[0] >= ENTITY_DIE) {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
  }
}

// 0x080CA700, と全く同じ
void IcebonIceCube_PreUpdateMode3(IcebonIceCube* p) {
  Entity* icebon = p->owner;
  if (icebon->mode[0] >= ENTITY_DISAPPEAR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (icebon->mode[0] >= ENTITY_DIE) {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
  }
}

void IcebonIceCube_Mode0(IcebonIceCube* p) {
  if ((p->body).hp >= 5) {
    SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 0));
  } else {
    SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 2));
  }
  UpdateSpriteAnimation(p);

  switch (p->mode[2]) {
    case 0: {
      p->targetY = p->pos.y;
      UNK_COORD(p)->y = p->pos.y;
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sIcebonIceCubeSize;
      p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;  // 0x801
      Hitbox_SetDefs(&p->body, &sIcebonIceCubeHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 y;
      p->targetY -= PIXEL(1) / 2;
      y = p->targetY - p->pos.y;
      if (y < 0) y += 7;
      p->pos.y += y >> 3;
      if (p->pos.y - UNK_COORD(p)->y <= -PIXEL(15)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 大きい氷が水面まで浮かんで足場になる, しばらくしたら崩れ始める
static void IcebonIceCube_Mode1(IcebonIceCube* p) {
  if ((p->body).hp > 4) {
    SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 1));
  } else {
    SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 3));
  }
  UpdateSpriteAnimation(p);

  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sIcebonIceCubeSize;
      p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;
      Hitbox_SetDefs(&p->body, &sIcebonIceCubeHitboxDefs[1]);
      p->work[2] = 48;
      UNK_COORD(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 stopped;
      s32 push;
      p->targetY -= PIXEL(1) / 2;
      stopped = FALSE;
      if (p->targetY < gWorld.sea) {
        p->targetY = gWorld.sea;
        stopped = TRUE;
      }
      push = Collision_PushOutDown(p->pos.x, p->targetY);
      if (push > 0) {
        p->targetY += push;
        stopped = TRUE;
      }
      // プレイヤーが乗っていたら少し沈む
      if (((p->body).status & BODY_STATUS_HIT) && (p->pos.y > pZero2->pos.y)) {
        UNK_COORD(p)->y = PIXEL(8);
      } else {
        UNK_COORD(p)->y = 0;
      }
      if (stopped && (--p->work[2] == 0)) {
        p->mode[1] = 2;
        p->mode[2] = 0;
      }
      p->pos.y += (p->targetY + UNK_COORD(p)->y - p->pos.y) / 8;
      break;
    }
  }
}

// 足場の氷がもやを出しながら潰れていき, 消える
static void IcebonIceCube_Mode2(IcebonIceCube* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      if ((p->body).hp > 4) {
        SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 1));
      } else {
        SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 3));
      }
      p->work[2] = 255;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if ((p->work[3] & 3) == 0) {
        s32 dx = (RANDOM(gRng) % PIXEL(24)) - PIXEL(14);
        s32 x = p->pos.x + dx;
        CreateIcebonIceCubeMist(x, p->pos.y + (RANDOM(gRng) & 0xFFF));
      }
      UpdateSpriteAnimation(p);
      p->spr.mag.y = p->work[2];
      p->work[2] -= 8;
      if (p->targetY < gWorld.sea) {
        p->targetY = gWorld.sea;
      }
      if (((p->body).status & BODY_STATUS_HIT) && (p->pos.y > pZero2->pos.y)) {
        UNK_COORD(p)->y = PIXEL(8);
      } else {
        UNK_COORD(p)->y = 0;
      }
      p->pos.y += (p->targetY + UNK_COORD(p)->y - p->pos.y) / 8;
      if (p->work[2] < 160) {
        p->flags2 &= ~ENTI_PHYSICS;
      }
      if (p->work[2] <= 8) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 小さい氷が浮かび上がっていく
static void IcebonIceCube_Mode3(IcebonIceCube* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 4));
      Hitbox_SetDefs(&p->body, &sIcebonIceCubeHitboxDefs[3]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 4;
        p->mode[2] = 0;
      }
      p->pos.y -= PIXEL(1) / 2;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 小さい氷が浮かび, 水面か天井に着いてしばらくしたら消え始める
static void IcebonIceCube_Mode4(IcebonIceCube* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sIcebonIceCubeHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 5));
      p->work[2] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 stopped;
      s32 push;
      p->pos.y -= PIXEL(1) / 2;
      stopped = FALSE;
      if (p->pos.y < gWorld.sea) {
        p->pos.y = gWorld.sea;
        stopped = TRUE;
      }
      push = Collision_PushOutDown(p->pos.x, p->pos.y);
      if (push > 0) {
        p->pos.y += push;
        stopped = TRUE;
      }
      if (stopped && (--p->work[2] == 0)) {
        p->mode[1] = 5;
        p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// もやを出しながら小さくなって消える
static void IcebonIceCube_Mode5(IcebonIceCube* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 5));
      p->work[2] = 255;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if ((p->work[3] & 3) == 0) {
        s32 dx = (RANDOM(gRng) % PIXEL(24)) - PIXEL(14);
        s32 x = p->pos.x + dx;
        CreateIcebonIceCubeMist(x, p->pos.y + (RANDOM(gRng) & 0xFFF));
      }
      UpdateSpriteAnimation(p);
      p->spr.mag.x = p->work[2];
      p->spr.mag.y = p->work[2];
      p->work[2] -= 8;
      if (p->work[2] <= 8) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const HitboxDef sIcebonIceCubeHitboxDefs[5] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-7), PIXEL(28), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(4), PIXEL(28), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(2), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(2), PIXEL(20), PIXEL(20)},
     },
};  // 0x0836FCE0

static const Rect sIcebonIceCubeSize = {PIXEL(0), -PIXEL(3), PIXEL(24), PIXEL(16)};  // 0x0836FD58

static const u8 sIcebonIceCubeInitModes[2] = {0, 3};  // 0x0836FD60

static const MotionID sIcebonIceCubeMotions[4] = {
    MOTION(OM017_ICEBON_ICE, 6),
    MOTION(OM017_ICEBON_ICE, 7),
    MOTION(OM017_ICEBON_ICE, 8),
    MOTION(OM017_ICEBON_ICE, 6),
};  // 0x0836FD62
