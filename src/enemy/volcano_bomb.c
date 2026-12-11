#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "stagerun.h"
#include "vfx.h"
#include "world.h"

typedef struct VolcanoBomb {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} VolcanoBomb;
static_assert(sizeof(VolcanoBomb) == sizeof(Enemy));

typedef void (*VolcanoBombFunc)(VolcanoBomb*);

static const u8 sVolcanoBombInitModes[2];
static const HitboxDef sVolcanoBombHitboxDefs[3];
static const MotionID sVolcanoBombMotions[4];

static void VolcanoBomb_Init(VolcanoBomb*);
static void VolcanoBomb_Update(VolcanoBomb*);
static void VolcanoBomb_Die(VolcanoBomb*);

const EnemyRoutine gVolcanoBombRoutine = {
    [ENTITY_INIT] = (void*)VolcanoBomb_Init,
    [ENTITY_UPDATE] = (void*)VolcanoBomb_Update,
    [ENTITY_DIE] = (void*)VolcanoBomb_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

VolcanoBomb* CreateVolcanoBomb(s32 x, s32 y) {
  VolcanoBomb* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_VOLCANO_BOMB);
    p->pos.x = x;
    p->pos.y = y;
    p->work[0] = 0;
  }
}

static void VolcanoBomb_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  // NOP
  return;
}

bool8 FUN_08071298(VolcanoBomb* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    VolcanoBomb_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void VolcanoBomb_Init(VolcanoBomb* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sVolcanoBombInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sVolcanoBombHitboxDefs, 4, VolcanoBomb_OnHit);
  p->pos.y = CAM->pos.y - PIXEL(112);
  VolcanoBomb_Update(p);
}

static void FUN_080713e8(VolcanoBomb*);
static void VolcanoBomb_Mode0(VolcanoBomb*);

static void VolcanoBomb_Update(VolcanoBomb* p) {
  static const VolcanoBombFunc sVolcanoBombUpdates1[1] = {
      FUN_080713e8,
  };
  static const VolcanoBombFunc sVolcanoBombUpdates2[1] = {
      VolcanoBomb_Mode0,
  };

  bool8 killed = FUN_08071298(p);
  if (!killed) {
    (sVolcanoBombUpdates1[p->mode[1]])(p);
    (sVolcanoBombUpdates2[p->mode[1]])(p);
  }
}

static void VolcanoBomb_Die(VolcanoBomb* p) {
  Coords32 c;

  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y;
  FUN_080b7ffc((Entity*)p, &c, (MotionID*)sVolcanoBombMotions, 4);
  PlaySound(SE_UNK_41);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static void FUN_080713e8(VolcanoBomb* p) {
  // nop
  return;
}

static const HitboxDef sVolcanoBombHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
     },
};

static const u8 sVolcanoBombInitModes[2] = {0, 0};

static const MotionID sVolcanoBombMotions[4] = {
    MOTION(OM031_VOLCANO_BOMB, 1),
    MOTION(OM031_VOLCANO_BOMB, 2),
    MOTION(OM031_VOLCANO_BOMB, 3),
    MOTION(OM031_VOLCANO_BOMB, 4),
};

// 落ちてきて床に着いたら爆発する
static void VolcanoBomb_Mode0(VolcanoBomb* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sVolcanoBombHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM031_VOLCANO_BOMB, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(10));
      if (dy < 0) {
        p->pos.y += dy;
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}
