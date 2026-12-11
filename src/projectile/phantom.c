#include "boss/phantom.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "sound.h"
#include "stagerun.h"
#include "tile.h"
#include "trig.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct PhantomProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[16];      // 0xB4
} PhantomProjectile;
static_assert(sizeof(PhantomProjectile) == sizeof(Projectile));

typedef void (*PhantomProjectileFunc)(PhantomProjectile*);
static const PhantomProjectileFunc sPhantomProjKind0Mode2Steps[3];

static void PhantomProj_Init(PhantomProjectile* p);
static void PhantomProj_Update(PhantomProjectile* p);
static void PhantomProj_Die(PhantomProjectile* p);

const ProjectileRoutine gPhantomProjectileRoutine = {
    [ENTITY_INIT] = (void*)PhantomProj_Init,
    [ENTITY_UPDATE] = (void*)PhantomProj_Update,
    [ENTITY_DIE] = (void*)PhantomProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const HitboxDef sPhantomProjHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(5), -PIXEL(5), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
};

static void PhantomProj_InitKind0(PhantomProjectile* p);
static void PhantomProj_InitKind1(PhantomProjectile* p);
static void PhantomProj_InitKind2(PhantomProjectile* p);
static void PhantomProj_InitKind3(PhantomProjectile* p);
static void PhantomProj_InitKind4(PhantomProjectile* p);
static void PhantomProj_InitKind5(PhantomProjectile* p);

static void PhantomProj_Init(PhantomProjectile* p) {
  static const PhantomProjectileFunc sPhantomProjInits[6] = {
      PhantomProj_InitKind0,
      PhantomProj_InitKind1,
      PhantomProj_InitKind2,
      PhantomProj_InitKind3,
      PhantomProj_InitKind4,
      PhantomProj_InitKind5,
  };
  (sPhantomProjInits[p->work[0]])(p);
}

static void PhantomProj_InitKind0(PhantomProjectile* p) {
  if ((p->owner)->mode[0] > 1) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  } else if (*((u16*)&(p->owner)->mode[2]) == 0x101) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0;
    EnableSpriteAnimation_Normal(p);
    p->renderPrio = 25;
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 3));
    PhantomProj_Update(p);
  }
}

static void PhantomProj_InitKind1(PhantomProjectile* p) {
  INIT_BODY(p, &sPhantomProjHitboxDefs[0], 0, NULL);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  PhantomProj_Update(p);
}

static void PhantomProj_InitKind2(PhantomProjectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  PhantomProj_Update(p);
}

static void PhantomProj_InitKind3(PhantomProjectile* p) {
  INIT_BODY(p, &sPhantomProjHitboxDefs[4], 0, NULL);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  PhantomProj_Update(p);
}

static void PhantomProj_InitKind5(PhantomProjectile* p) {
  INIT_BODY(p, &sPhantomProjHitboxDefs[6], 0, NULL);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  PhantomProj_Update(p);
}

static void PhantomProj_UpdateKind0(PhantomProjectile* p);
static void PhantomProj_UpdateKind1(PhantomProjectile* p);
void PhantomProj_UpdateKind2(PhantomProjectile* p);
PhantomProjectile* CreatePhantomKunai(Coords32*, s32, u8, u8);

void PhantomProj_UpdateKind3(PhantomProjectile* p);
void PhantomProj_UpdateKind4(PhantomProjectile* p);
static void PhantomProj_UpdateKind5(PhantomProjectile* p);

static void PhantomProj_Update(PhantomProjectile* p) {
  static const PhantomProjectileFunc sPhantomProjUpdates[6] = {
      PhantomProj_UpdateKind0,
      PhantomProj_UpdateKind1,
      PhantomProj_UpdateKind2,
      PhantomProj_UpdateKind3,
      PhantomProj_UpdateKind4,
      PhantomProj_UpdateKind5,
  };
  (sPhantomProjUpdates[p->work[0]])(p);
  UpdateSpriteAnimation(p);
}

static void PhantomProj_Kind0Mode0(PhantomProjectile* p);
static void PhantomProj_Kind0Mode1(PhantomProjectile* p);
static void PhantomProj_Kind0Mode2(PhantomProjectile* p);

static void PhantomProj_UpdateKind0(PhantomProjectile* p) {
  static const PhantomProjectileFunc sPhantomProjKind0Modes[3] = {
      PhantomProj_Kind0Mode0,
      PhantomProj_Kind0Mode1,
      PhantomProj_Kind0Mode2,
  };

  if ((p->owner)->mode[0] >= 2) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  (sPhantomProjKind0Modes[p->mode[1]])(p);
}

static const PhantomProjectileFunc sPhantomProjKind1Modes[2];
static const PhantomProjectileFunc sPhantomProjKind4Modes[2];
static const PhantomProjectileFunc sPhantomProjKind2Modes[3];
static const PhantomProjectileFunc sPhantomProjKind3Modes[2];

bool8 PhantomProj_MoveShurikenStraight(Entity* e, Coords32* a, Coords32* b, Coords32* c);

static void PhantomProj_Kind0Mode0(PhantomProjectile* p) {
  s32 x = (p->owner->pos).x;
  s32 y = (p->owner->pos).y;
  s32 flip = (p->owner->flags >> 4) & 1;
  s32 dir;
  SET_FACING(p, flip);
  dir = -1;
  if (!flip) {
    dir = 1;
  }
  p->pos.x = x + dir * PIXEL(16);
  p->pos.y = y - PIXEL(28);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 1;
    SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 1));
  }
}

static void PhantomProj_Kind0Mode1(PhantomProjectile* p) {
  s32 x, y, flip, dir;
  if (p->owner->mode[3] > 2) {
    p->mode[1] = 2, p->mode[2] = 0;
    PhantomProj_Kind0Mode2(p);
    return;
  }
  x = (p->owner->pos).x;
  y = (p->owner->pos).y;
  flip = (p->owner->flags >> 4) & 1;
  SET_FACING(p, flip);
  dir = -1;
  if (!flip) {
    dir = 1;
  }
  p->pos.x = x + dir * PIXEL(14);
  p->pos.y = y - PIXEL(23);
}

static void PhantomProj_Kind0Mode2(PhantomProjectile* p) {
  Entity* q = p->owner;
  if (q->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  (sPhantomProjKind0Mode2Steps[p->mode[2]])(p);
  if ((q->link == (Entity*)p) && (q->mode[2] <= 4)) {
    if (q->mode[2] == 4) {
      q->pos = p->pos;
    }
  } else if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 大手裏剣を親の向いている側へ投げ始める
// 残差はレジスタ割当のみ (mode[2] の 1 と & 1 の共有, dir の写し, x/y の置き場), 命令数 +5
// 試済: 三項演算子, bool8 の flip, 親を局所変数に受ける, 未: Tier C の宣言順
NON_MATCH void PhantomProj_Kind0Mode2Step0(PhantomProjectile* p) {
#ifdef NONMATCHING_C
  s32 x, y, flip, dir;
  INIT_BODY(p, &sPhantomProjHitboxDefs[2], 0, NULL);
  p->mode[2] = 1;
  SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 0));
  x = (p->owner->pos).x;
  y = (p->owner->pos).y;
  flip = (p->owner->flags >> 4) & 1;
  SET_FACING(p, !flip);
  dir = flip ? 1 : -1;
  p->pos.x = x + dir * PIXEL(33);
  p->pos.y = y - PIXEL(14);
  VELOCITY(p)->x = dir * PIXEL(4);
  VELOCITY(p)->y = 0;
  UNK_COORD(p)->x = dir * -PIXEL(0.25);
#else
  INCFUNC("asm/func/PhantomProj_Kind0Mode2Step0.inc");
#endif
}

void PhantomProj_Kind0Mode2Step1(PhantomProjectile* p) {
  if (PhantomProj_MoveShurikenStraight(p->owner, &p->pos, VELOCITY(p), UNK_COORD(p))) {
    p->mode[2] = 2;
  }
}

bool8 PhantomProj_MoveShurikenSwing(Entity* e, Coords32* a, Coords32* b, Coords32* c);

void PhantomProj_Kind0Mode2Step2(PhantomProjectile* p) {
  if (PhantomProj_MoveShurikenSwing(p->owner, &p->pos, VELOCITY(p), UNK_COORD(p))) {
    p->mode[2] = 1;
  }
}

static void PhantomProj_UpdateKind1(PhantomProjectile* p) { (sPhantomProjKind1Modes[p->mode[1]])(p); }

static void PhantomProj_Kind1Mode1(PhantomProjectile* p);

void PhantomProj_Kind1Mode0(PhantomProjectile* p) {
  SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 5));
  p->angle = p->work[2] + 0x20;
  p->mode[1] = 1;
  PhantomProj_Kind1Mode1(p);
}

static void PhantomProj_Kind1Mode1(PhantomProjectile* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (p->work[1] != 0) {
    s32 dx = COS(p->work[2]) * 8;
    s32 dy = SIN(p->work[2]) * 8;
    if (Collision_GetAttrAt(p->pos.x + dx, p->pos.y + dy)) {
      PlaySound(SE_PHANTOM_SE);
      p->work[0] = 4;
      p->mode[1] = 0;
    }
  }
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void PhantomProj_InitKind4(PhantomProjectile* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  PhantomProj_Update(p);
}

static void PhantomProj_Kind4Mode1(PhantomProjectile* p);

void PhantomProj_UpdateKind4(PhantomProjectile* p) { (sPhantomProjKind4Modes[p->mode[1]])(p); }

static void PhantomProj_Kind4Mode0(PhantomProjectile* p) {
  EXIT_BODY(p);
  SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 5));
  p->angle = p->work[2] + 0x20;
  VELOCITY(p)->y -= PIXEL(6);
  p->work[3] = 28;
  p->mode[1] = 1;
  PhantomProj_Kind4Mode1(p);
}

// 壁に刺さったクナイ, 点滅しながら跳ねて転がり消える
static void PhantomProj_Kind4Mode1(PhantomProjectile* p) {
  s32 dx, dy, push;
  if ((--p->work[3] >> 1) & 1) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
  }
  if (p->work[3] == 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) {
    VELOCITY(p)->y = PIXEL(7);
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  dx = COS(p->work[2]) * 8;
  dy = SIN(p->work[2]) * 8;
  push = Collision_PushOutUp(p->pos.x + dx, p->pos.y + dy);
  if (push < 0) {
    PlaySound(SE_PHANTOM_SE);
    p->pos.y += push;
    VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, Q8(-0.9));
  }
  p->work[2] += (VELOCITY(p)->x > 0) ? 8 : -8;
  p->angle = p->work[2] + 0x20;
}

void PhantomProj_UpdateKind2(PhantomProjectile* p) { (sPhantomProjKind2Modes[p->mode[1]])(p); }

static void PhantomProj_Kind2Mode1(PhantomProjectile* p);

void PhantomProj_Kind2Mode0(PhantomProjectile* p) {
  SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 5));
  p->mode[1] = 1;
  PhantomProj_Kind2Mode1(p);
}

// 十字手裏剣の刃, 中心の周りを回りながら付いていく
static void PhantomProj_Kind2Mode1(PhantomProjectile* p) {
  Entity* q = p->owner;
  if (q->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  // FAKEMATCH(staged-store)
  p->pos.x = q->pos.x;
  p->pos.x += COS(p->work[2]) * 8;
  p->pos.y = q->pos.y;
  p->pos.y += SIN(p->work[2]) * 8;
  p->angle = p->work[2] + 0x20;
  p->work[2] += 8;
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

void PhantomProj_Kind2Mode2(PhantomProjectile* p) {}

void PhantomProj_UpdateKind3(PhantomProjectile* p) { (sPhantomProjKind3Modes[p->mode[1]])(p); }

static void PhantomProj_Kind3Mode1(PhantomProjectile* p);

void PhantomProj_Kind3Mode0(PhantomProjectile* p) {
  SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 2));
  p->angle = p->work[2] + 0x20;
  p->mode[1] = 1;
  p->work[3] = 0;
  PhantomProj_Kind3Mode1(p);
}

// 十字手裏剣, 飛びながら一定間隔で四方にクナイを撒き, 地形に当たると消える
static void PhantomProj_Kind3Mode1(PhantomProjectile* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (p->work[3] % 10 == 0) {
    s32 i;
    for (i = 0; i < 4; i++) {
      u8 angle = p->work[3] * 16 + i * 64;
      Coords32 c = p->pos;
      c.x += COS(angle) * 8;
      c.y += SIN(angle) * 8;
      CreatePhantomKunai(&c, PIXEL(3.75), angle, 0);
    }
  }
  p->work[3]++;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8))) {
    PlaySound(SE_PHANTOM_SE);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void PhantomProj_UpdateKind5(PhantomProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void PhantomProj_Die(PhantomProjectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
}

PhantomProjectile* CreatePhantomProj(Entity* parent, u8 kind) {
  PhantomProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_40);
    p->work[0] = kind;
    p->owner = parent;
  }
  return p;
}

PhantomProjectile* CreatePhantomKunai(Coords32* c, s32 speed, u8 angle, u8 a3) {
  PhantomProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_40);
    p->work[0] = 1;
    p->pos = *c;
    VELOCITY(p)->x = Q8_MUL(COS(angle), speed);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), speed);
    p->work[2] = angle;
    p->work[1] = a3;
  }
  return p;
}

static PhantomProjectile* CreatePhantomCrossShurikenBlade(Entity* parent, u8 n) {
  PhantomProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_40);
    p->work[0] = 2;
    p->work[2] = n;
    p->owner = parent;
  }
  return p;
}

PhantomProjectile* CreatePhantomCrossShuriken(Coords32* c, s32 speed, u8 angle) {
  PhantomProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_40);
    p->work[0] = 3;
    p->pos = *c;
    VELOCITY(p)->x = Q8_MUL(COS(angle), speed);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), speed);
    p->work[2] = angle;
    CreatePhantomCrossShurikenBlade((Entity*)p, 0x00);
    CreatePhantomCrossShurikenBlade((Entity*)p, 0x40);
    CreatePhantomCrossShurikenBlade((Entity*)p, 0x80);
    CreatePhantomCrossShurikenBlade((Entity*)p, 0xC0);
  }
  return p;
}

PhantomProjectile* CreatePhantomBlastHitbox(Entity* parent) {
  PhantomProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_40);
    p->work[0] = 5;
    p->owner = parent;
  }
  return p;
}

// 手裏剣をまっすぐ動かし, 部屋の端を越えて外向きに進んでいたら TRUE
// 残差は x と差のレジスタ割当だけ (2 hunk, 命令数 -1)
// 原典は x - PIXEL(38) を先に作ってから arenaLeft を引く, x - PIXEL(38) - arenaLeft と書いても x - (arenaLeft + PIXEL(38)) に畳まれる
// 試済: 局所変数に受ける, 端の座標の足し方, 未: x を a->x から読み直す書き方
NON_MATCH bool8 PhantomProj_MoveShurikenStraight(Entity* e, Coords32* a, Coords32* b, Coords32* c) {
#ifdef NONMATCHING_C
  s32 dx = b->x;
  s32 x = a->x + dx;
  u32 limit;
  s32 d;
  a->x = x;
  a->y += b->y;
  limit = ((BossPhantom*)e)->arenaWidth - PIXEL(76);
  d = x - (((BossPhantom*)e)->arenaLeft + PIXEL(38));
  if ((d > limit) && (d * dx > 0)) {
    return TRUE;
  }
  return FALSE;
#else
  INCFUNC("asm/func/PhantomProj_MoveShurikenStraight.inc");
#endif
}

bool8 PhantomProj_MoveShurikenSwing(Entity* e, Coords32* a, Coords32* b, Coords32* c) {
  s32 ax = c->x;
  s32 vx = b->x + ax;
  s32 vy;
  b->x = vx;
  vy = b->y;
  if (vy > -128) {
    vy -= 8;
    b->y = vy;
  }
  a->x += vx;
  a->y += vy;
  if (!((vx >= -0x3FF) && (vx <= 0x3FF))) {
    c->x = -ax;
    return TRUE;
  }
  return FALSE;
}

void PhantomProj_Kind0Mode2Step0(PhantomProjectile* p);
void PhantomProj_Kind0Mode2Step1(PhantomProjectile* p);
void PhantomProj_Kind0Mode2Step2(PhantomProjectile* p);

static const PhantomProjectileFunc sPhantomProjKind0Mode2Steps[3] = {
    PhantomProj_Kind0Mode2Step0,
    PhantomProj_Kind0Mode2Step1,
    PhantomProj_Kind0Mode2Step2,
};

void PhantomProj_Kind1Mode0(PhantomProjectile* p);
static void PhantomProj_Kind1Mode1(PhantomProjectile* p);

static const PhantomProjectileFunc sPhantomProjKind1Modes[2] = {
    PhantomProj_Kind1Mode0,
    PhantomProj_Kind1Mode1,
};

static void PhantomProj_Kind4Mode0(PhantomProjectile* p);
static void PhantomProj_Kind4Mode1(PhantomProjectile* p);

static const PhantomProjectileFunc sPhantomProjKind4Modes[2] = {
    PhantomProj_Kind4Mode0,
    PhantomProj_Kind4Mode1,
};

void PhantomProj_Kind2Mode0(PhantomProjectile* p);
static void PhantomProj_Kind2Mode1(PhantomProjectile* p);
void PhantomProj_Kind2Mode2(PhantomProjectile* p);

static const PhantomProjectileFunc sPhantomProjKind2Modes[3] = {
    PhantomProj_Kind2Mode0,
    PhantomProj_Kind2Mode1,
    PhantomProj_Kind2Mode2,
};

void PhantomProj_Kind3Mode0(PhantomProjectile* p);
static void PhantomProj_Kind3Mode1(PhantomProjectile* p);

static const PhantomProjectileFunc sPhantomProjKind3Modes[2] = {
    PhantomProj_Kind3Mode0,
    PhantomProj_Kind3Mode1,
};
