#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"

// for Volteel Biblio's thunder
typedef struct VolteelProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 rotation;        // 0xB4
  u8 unk_b5[15];      // 0xB5
} VolteelProjectile;
static_assert(sizeof(VolteelProjectile) == sizeof(Projectile));

static const HitboxDef sVolteelProjHitboxDefs[4];

static void VolteelProj_Init(VolteelProjectile* p);
static void VolteelProj_Update(VolteelProjectile* p);
static void VolteelProj_Die(VolteelProjectile* p);

const ProjectileRoutine gVolteelProjectileRoutine = {
    [ENTITY_INIT] = (void*)VolteelProj_Init,
    [ENTITY_UPDATE] = (void*)VolteelProj_Update,
    [ENTITY_DIE] = (void*)VolteelProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

VolteelProjectile* CreateVolteelThunderBall(Entity* q, Coords32* c) {
  VolteelProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_12);
    p->work[0] = 0;
    p->pos = *c;
    p->owner = q;
  }
  return p;
}

Projectile* CreateVolteelTailLaser(Entity* e, Coords32* c, Coords32* d, u8 angle) {
  VolteelProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_12);
    p->work[0] = 1;
    (*VELOCITY(p)) = *d;
    p->pos = *c;
    p->owner = e;
    p->rotation = angle;
  }
  return (void*)p;
}

static void VolteelProj_Init(VolteelProjectile* p) {
  EnableSpriteAnimation_Affine(p);
  p->angle = 0, (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    INIT_BODY(p, &sVolteelProjHitboxDefs[0], 1, NULL);
  } else if (p->work[0] == 1) {
    INIT_BODY(p, &sVolteelProjHitboxDefs[1], 1, NULL);
  }
  p->work[2] = 0xFF;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  VolteelProj_Update(p);
}

static void VolteelProj_Kind0Mode0(VolteelProjectile* p);
static void VolteelProj_ThunderBall(VolteelProjectile* p);

static void VolteelProj_Kind1Mode0(VolteelProjectile* p);
static void VolteelProj_TailLaser(VolteelProjectile* p);

typedef void (*VolteelProjectileFunc)(VolteelProjectile*);

static void VolteelProj_Update(VolteelProjectile* p) {
  static const VolteelProjectileFunc sVolteelProjKind0Modes[2] = {
      VolteelProj_Kind0Mode0,
      VolteelProj_ThunderBall,
  };
  static const VolteelProjectileFunc sVolteelProjKind1Modes[2] = {
      VolteelProj_Kind1Mode0,
      VolteelProj_TailLaser,
  };
  static const VolteelProjectileFunc* const sVolteelProjModes[2] = {
      sVolteelProjKind0Modes,
      sVolteelProjKind1Modes,
  };
  ((sVolteelProjModes[p->work[0]])[p->mode[1]])(p);
}

static void VolteelProj_Die(VolteelProjectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void VolteelProj_Kind0Mode0(VolteelProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// 電撃弾, しばらく溜めてからゼロの方へ進み, 時間切れか打ち消されると縮んで消える
static void VolteelProj_ThunderBall(VolteelProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 1));
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] != 0) {
          break;
        }
      }
      p->work[2] = 160;
      p->mode[2]++;
      break;
    }
    case 2: {
      s32 y, dist;
      VELOCITY(p)->x = pZero2->pos.x - p->pos.x;
      y = p->pos.y + PIXEL(16);
      VELOCITY(p)->y = pZero2->pos.y - y;
      dist = Sqrt(POW2(VELOCITY(p)->x >> 2) + POW2(VELOCITY(p)->y >> 2)) * 4;
      if (dist != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / dist;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / dist;
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(0.75));
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      if ((--p->work[2] == 0) || (p->owner->mode[0] >= ENTITY_DIE)) {
        p->work[2] = 30;
        p->work[3] |= 255;
        EXIT_BODY(p);
        p->mode[2]++;
      } else if ((p->body).status & (BODY_STATUS_CANCELED | BODY_STATUS_HIT_GUARD)) {
        p->work[2] = 30;
        p->work[3] |= 255;
        EXIT_BODY(p);
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      p->work[3] += -p->work[3] >> 4;
      (p->spr).mag.x = p->work[3];
      (p->spr).mag.y = p->work[3];
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void VolteelProj_Kind1Mode0(VolteelProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// 尻尾のレーザー, 決まった角度へまっすぐ伸び, しばらくすると消える
static void VolteelProj_TailLaser(VolteelProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    EXIT_BODY(p);
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 0));
      SET_FACING(p, TRUE);
      p->work[2] = 255;
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(4));
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(4));
      p->angle = p->rotation;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const HitboxDef sVolteelProjHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_THUNDER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     attr : {atk : {element : ELEMENT_THUNDER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     attr : {atk : {element : ELEMENT_THUNDER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(10), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     attr : {atk : {element : ELEMENT_THUNDER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(20), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
};
