#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "solid.h"

// Tretista

typedef struct Solid13Object {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[12];      // 0xB4
  u8 unk_c0;          // 0xC0
  u8 pad_c1[3];       // 0xC1
} Solid13Object;
static_assert(sizeof(Solid13Object) == sizeof(Solid));

typedef void (*Solid13ObjectFunc)(Solid13Object*);

static const Rect sSolid13Size;

static const HitboxDef HitboxDef_ARRAY_0837025c[2];
static const HitboxDef HitboxDef_ARRAY_0837028c[2];

static void Solid13_Init(Solid13Object* p);
static void Solid13_Update(Solid13Object* p);
static void Solid13_Die(Solid13Object* p);

const SolidRoutine gSolid13Routine = {
    [ENTITY_INIT] = (void*)Solid13_Init,
    [ENTITY_UPDATE] = (void*)Solid13_Update,
    [ENTITY_DIE] = (void*)Solid13_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Solid* CreateSolid13(Entity* e, Coords32* c, Coords32* d, u8 n) {
  Solid13Object* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_UNK_013);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = d->x, VELOCITY(p)->y = d->y;
    p->owner = e;
  }
  return (void*)p;
}

static void Solid13_Init(Solid13Object* p) {
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sSolid13Size;
  p->physicsAttr = SHAPE_BLOCK;
  p->flags |= FLIPABLE;
  p->flags &= ~DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &HitboxDef_ARRAY_0837025c[0], 1, NULL);
  INIT_BODY(p, &HitboxDef_ARRAY_0837028c[0], 1, NULL);
  p->unk_c0 = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  Solid13_Update(p);
}

static void _Solid13_Update(Solid13Object* p);

static void Solid13_Update(Solid13Object* p) {
  static const Solid13ObjectFunc sSolid13Updates[1] = {
      _Solid13_Update,
  };
  (sSolid13Updates[p->mode[1]])(p);
}

static void Solid13_Die(Solid13Object* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

// 0x080CE438
static void _Solid13_Update(Solid13Object* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Entity* e = (Entity*)p->owner;
      p->pos = e->pos;
      if (e->mode[0] >= ENTITY_DIE) {
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
        EXIT_BODY(p);
        Solid13_Die(p);
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
        EXIT_BODY(p);
        Solid13_Die(p);
      }
      break;
    }
    default: {
      break;
    }
  }
}

static const HitboxDef HitboxDef_ARRAY_0837025c[2] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
           },
};

static const HitboxDef HitboxDef_ARRAY_0837028c[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 5,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(28), PIXEL(76), PIXEL(76)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(28), PIXEL(76), PIXEL(76)},
           },
};

static const Rect sSolid13Size = {PIXEL(0), -PIXEL(30), PIXEL(56), PIXEL(56)};
