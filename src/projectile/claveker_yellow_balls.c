#include "enemy/claveker.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// 組込みの abs だとコンパイラが結果を 0 以上と見なして比較をまとめてしまい一致しないので, 条件分岐で絶対値を取る
static inline s32 abs32(s32 n) {
  s32 val = n;
  if (n < 0) {
    val = -val;
  }
  return val;
}

typedef struct ClavekerYellowBalls {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} ClavekerYellowBalls;
static_assert(sizeof(ClavekerYellowBalls) == sizeof(Projectile));

typedef void (*ClavekerYellowBallsFunc)(ClavekerYellowBalls*);

static const HitboxDef sClavekerYellowBallsHitboxDefs[2];

static void ClavekerYellowBalls_Init(ClavekerYellowBalls* p);
static void ClavekerYellowBalls_Update(ClavekerYellowBalls* p);
static void ClavekerYellowBalls_Die(ClavekerYellowBalls* p);

const ProjectileRoutine gClavekerYellowBallsRoutine = {
    [ENTITY_INIT] = (void*)ClavekerYellowBalls_Init,
    [ENTITY_UPDATE] = (void*)ClavekerYellowBalls_Update,
    [ENTITY_DIE] = (void*)ClavekerYellowBalls_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

ClavekerYellowBalls* FUN_080aed8c(Entity* claveker, Coords32* c1, Coords32* c2, u8 n) {
  ClavekerYellowBalls* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_39);
    p->work[0] = n, p->work[1] = 0;
    p->pos.x = c1->x, p->pos.y = c1->y;
    UNK_COORD(p)->x = c2->x, UNK_COORD(p)->y = c2->y;
    p->owner = claveker;
  }
  return p;
}

static void ClavekerYellowBalls_Init(ClavekerYellowBalls* p) {
  if (p->work[1] == 0) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sClavekerYellowBallsHitboxDefs[0], 2, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 0xFF;
  ClavekerYellowBalls_Update(p);
}

static void FUN_080aeefc(ClavekerYellowBalls* p);

static void ClavekerYellowBalls_Update(ClavekerYellowBalls* p) {
  static const ClavekerYellowBallsFunc sClavekerYellowBallsUpdates[1] = {
      FUN_080aeefc,
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    ClavekerYellowBalls_Die(p);
    return;
  }
  (sClavekerYellowBallsUpdates[p->mode[1]])(p);
}

static void ClavekerYellowBalls_Die(ClavekerYellowBalls* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void FUN_080aeefc(ClavekerYellowBalls* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    if ((p->owner)->mode[0] < ENTITY_DIE) {
      ((Claveker*)p->owner)->unk_b9++;
    }
    if (((Claveker*)p->owner)->unk_b9 > 7) {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
      TryDropItem(6, &p->pos);
    }
  } else if ((p->body).status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 10));
        VELOCITY(p)->y = 0;
        // IDIOM(plus-minus-n)
        VELOCITY(p)->x = (RANDOM(gRng) % 0x1E0) - 0xF0;
        p->work[2] = 120;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        VELOCITY(p)->y += PIXEL(1) / 4;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        {
          s32 push = Collision_PushOutUp(p->pos.x, p->pos.y);
          if (push != 0 && push >= -PIXEL(7)) {
            s32 pushH;
            if (VELOCITY(p)->x > 0) {
              pushH = Collision_PushOutLeft(p->pos.x, p->pos.y);
            } else {
              pushH = Collision_PushOutRight(p->pos.x, p->pos.y);
            }
            if (pushH == 0) {
              VELOCITY(p)->y = -(VELOCITY(p)->y >> 1);
            } else if (pushH == -1) {
              VELOCITY(p)->y = -(VELOCITY(p)->y >> 1);
            } else if (abs32(pushH) > PIXEL(1) && abs32(pushH) <= PIXEL(7) && abs32(pushH) <= abs32(push)) {
              VELOCITY(p)->x = -VELOCITY(p)->x;
            } else {
              VELOCITY(p)->y = -(VELOCITY(p)->y >> 1);
            }
            p->mode[2]++;
          }
        }
        UpdateSpriteAnimation(p);
        break;
      }
      case 2: {
        VELOCITY(p)->y += PIXEL(1) / 4;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        UpdateSpriteAnimation(p);
        break;
      }
    }
  }
}

static const HitboxDef sClavekerYellowBallsHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
};
