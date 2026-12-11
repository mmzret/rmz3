#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct WormerRockDrone {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} WormerRockDrone;
static_assert(sizeof(WormerRockDrone) == sizeof(Enemy));

typedef void (*WormerRockDroneFunc)(WormerRockDrone*);

static void WormerRockDrone_Init(WormerRockDrone*);
static void WormerRockDrone_Update(WormerRockDrone*);
static bool8 WormerRockDrone_CheckDeath(WormerRockDrone*);
static void WormerRockDrone_Die(WormerRockDrone*);

const EnemyRoutine gWormerRockDroneRoutine = {
    [ENTITY_INIT] = (void*)WormerRockDrone_Init,
    [ENTITY_UPDATE] = (void*)WormerRockDrone_Update,
    [ENTITY_DIE] = (void*)WormerRockDrone_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void nop_08076fe4(WormerRockDrone*);

static const WormerRockDroneFunc sWormerRockDroneUpdates1[1] = {
    nop_08076fe4,
};

static void WormerRockDrone_Mode0(WormerRockDrone*);

static const WormerRockDroneFunc sWormerRockDroneUpdates2[1] = {
    WormerRockDrone_Mode0,
};

static void WormerRockDrone_Death0(WormerRockDrone*);

static const WormerRockDroneFunc sWormerRockDroneDeads[1] = {
    WormerRockDrone_Death0,
};

static const HitboxDef sWormerRockDroneHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
};

static const u8 sWormerRockDroneInitModes[2] = {0, 0};

static const MotionID sWormerRockDroneMotions[2] = {
    MOTION(OM044_WORMER_ROCK_DRONE, 2),
    MOTION(OM044_WORMER_ROCK_DRONE, 3),
};

// ワーマーの岩の破片を angle の向きに飛ばす (pal は色)
void CreateWormerRockDrone(s32 x, s32 y, u8 angle, u8 pal) {
  WormerRockDrone* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_WORMER_ROCK_DRONE);
    p->work[0] = 0;
    p->work[2] = pal;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = COS(angle);
    VELOCITY(p)->y = SIN(angle);
  }
}

static void WormerRockDrone_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static bool8 WormerRockDrone_CheckDeath(WormerRockDrone* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    WormerRockDrone_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void WormerRockDrone_Init(WormerRockDrone* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sWormerRockDroneInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sWormerRockDroneHitboxDefs, 6, WormerRockDrone_OnHit);
  WormerRockDrone_Update(p);
}

static void WormerRockDrone_Update(WormerRockDrone* p) {
  bool8 killed = WormerRockDrone_CheckDeath(p);
  if (!killed) {
    (sWormerRockDroneUpdates1[p->mode[1]])(p);
    (sWormerRockDroneUpdates2[p->mode[1]])(p);
  }
}

static void WormerRockDrone_Die(WormerRockDrone* p) { (sWormerRockDroneDeads[p->mode[1]])(p); }

static void nop_08076fe4(WormerRockDrone* p) {}

// 渡された向きにまっすぐ飛び, 画面から離れたら消え, 地形に当たったら砕ける
static void WormerRockDrone_Mode0(WormerRockDrone* p) {
  switch (p->mode[2]) {
    case 0: {
      p->palID = p->work[2];
      SetSpriteAnimation(p, MOTION(OM044_WORMER_ROCK_DRONE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      } else if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 0;
      }
      break;
    }
  }
}

static void WormerRockDrone_Death0(WormerRockDrone* p) {
  Coords32 c;
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sWormerRockDroneMotions, 2);
  PlaySound(SE_UNK_122);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}
