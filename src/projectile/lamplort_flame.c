#include "projectile/lamplort_flame.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"

typedef void (*LamplortFlameFunc)(LamplortFlame*);

// ランプロートの炎

static const ProjectileFunc sLamplortFlameModes[4];
static const HitboxDef sLamplortFlameHitboxDefs[6];

static void LamplortFlame_Init(LamplortFlame* p);
static void LamplortFlame_Update(LamplortFlame* p);
static void LamplortFlame_Die(LamplortFlame* p);

const ProjectileRoutine gLamplortFlameRoutine = {
    [ENTITY_INIT] = (void*)LamplortFlame_Init,
    [ENTITY_UPDATE] = (void*)LamplortFlame_Update,
    [ENTITY_DIE] = (void*)LamplortFlame_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

LamplortFlame* CreateLamplortFlame(Entity* e, Coords32* c, u8 r2, u8 r3) {
  LamplortFlame* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_6);
    p->work[0] = r2, p->work[1] = r3;
    (*VELOCITY(p)) = *c;
    p->owner = e;
  }
  return p;
}

static void LamplortFlame_Init(LamplortFlame* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sLamplortFlameHitboxDefs[0], 1, NULL);
  p->pos.x = ((p->owner)->pos).x;
  p->pos.y = ((p->owner)->pos).y;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  LamplortFlame_Update(p);
}

static void LamplortFlame_Mode0(LamplortFlame* p);
static void LamplortFlame_Mode1(LamplortFlame* p);
static void LamplortFlame_Mode2(LamplortFlame* p);
static void LamplortFlame_Mode3(LamplortFlame* p);

// ランプロート本体が死んでる or メットールなら、こいつも消える, そうでないなら、通常の更新(本体と左右を揃える)
static void LamplortFlame_Update(LamplortFlame* p) {
  // 0x0836ABE8
  static const LamplortFlameFunc sLamplortFlameModes[4] = {
      LamplortFlame_Mode0,
      LamplortFlame_Mode1,
      LamplortFlame_Mode2,
      LamplortFlame_Mode3,
  };

  Entity* l = p->owner;
  if (l->mode[0] < ENTITY_DIE) {
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      EXIT_BODY(p);
    } else {
      goto _UPDATE;
    }
  }

  SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  LamplortFlame_Die(p);
  return;

_UPDATE:
  SET_FACING(p, (l->flags & X_FLIP) != 0);
  (sLamplortFlameModes[p->mode[1]])(p);
}

static void LamplortFlame_Die(LamplortFlame* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 炎を出していない間は隠れて待ち, 火を吹く合図が来たら吹き始める
static void LamplortFlame_Mode0(LamplortFlame* p) {
  Entity* l = p->owner;
  if (l->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    LamplortFlame_Die(p);
    return;
  }

  SET_FACING(p, (l->flags & X_FLIP) != 0);
  if (p->signals & 1) {
    p->signals = 0;
    p->mode[1] = 1, p->mode[2] = 0;
    return;
  }
  if (p->mode[2] == 0) {
    p->flags &= ~DISPLAY;
    Hitbox_SetDefs(&p->body, &sLamplortFlameHitboxDefs[0]);
    p->mode[2]++;
  }
}

// 炎を吹き出し, コマに合わせて当たり判定を伸ばしてから吹き続ける段階へ
static void LamplortFlame_Mode1(LamplortFlame* p) {
  Entity* l = p->owner;
  if (l->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    LamplortFlame_Die(p);
    return;
  }

  SET_FACING(p, (l->flags & X_FLIP) != 0);
  if (p->signals & 2) {
    p->signals = 0;
    p->mode[1] = 0, p->mode[2] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 5));
      Hitbox_SetDefs(&p->body, &sLamplortFlameHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 1) {
        Hitbox_SetDefs(&p->body, &sLamplortFlameHitboxDefs[2]);
        p->mode[2]++;
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 炎を吹き続け, 止める合図か本体が倒れたら炎が消えていく段階へ
static void LamplortFlame_Mode2(LamplortFlame* p) {
  Entity* l = p->owner;
  if (l->mode[0] >= ENTITY_DIE) {
    p->signals = 0;
    p->mode[1] = 3, p->mode[2] = 0;
    return;
  }

  SET_FACING(p, (l->flags & X_FLIP) != 0);
  if (p->signals & 2) {
    p->signals = 0;
    p->mode[1] = 3, p->mode[2] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 7));
      Hitbox_SetDefs(&p->body, &sLamplortFlameHitboxDefs[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void LamplortFlame_Mode3(LamplortFlame* p) {
  Entity* l = p->owner;
  if (l->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    LamplortFlame_Die(p);
    return;
  }

  SET_FACING(p, (l->flags & X_FLIP) != 0);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 9));
      Hitbox_SetDefs(&p->body, &sLamplortFlameHitboxDefs[5]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

static const HitboxDef sLamplortFlameHitboxDefs[6] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(2), PIXEL(2)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(35), PIXEL(-14), PIXEL(29), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(48), PIXEL(-15), PIXEL(45), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(44), PIXEL(-13), PIXEL(45), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(74), PIXEL(-18), PIXEL(17), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(2), PIXEL(2)},
     },
};  // 0x0836ABF8
