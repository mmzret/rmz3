#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "stagerun.h"
#include "vfx.h"

typedef struct OmegaZeroRock {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} OmegaZeroRock;
static_assert(sizeof(OmegaZeroRock) == sizeof(Enemy));

typedef void (*OmegaZeroRockFunc)(OmegaZeroRock*);

static void OmegaZeroRock_Init(OmegaZeroRock*);
static void OmegaZeroRock_Update(OmegaZeroRock*);
static void OmegaZeroRock_Die(OmegaZeroRock*);

const EnemyRoutine gOmegaZeroRockRoutine = {
    [ENTITY_INIT] = (void*)OmegaZeroRock_Init,
    [ENTITY_UPDATE] = (void*)OmegaZeroRock_Update,
    [ENTITY_DIE] = (void*)OmegaZeroRock_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// オメガのチャージセイバーで落とす岩, x の左右 48 ドットのどこかから降らせる (n は何個目か, 3 個まで続けて降る)
void CreateOzChargeSaberRock(s32 x, u8 n) {
  s32 y;
  s32 prev_x = x;

  x -= PIXEL(48);
  x += (RANDOM(gRng) % PIXEL(96));

  y = CAM->pos.y - PIXEL(112);

  {
    OmegaZeroRock* p = AllocEntityLast(gEnemyHeaderPtr);
    if (p != NULL) {
      INIT_ENEMY_ROUTINE(p, ENEMY_OZ_ROCK);
      p->work[0] = 0;
      p->pos.x = x, p->pos.y = y;
      UNK_COORD(p)->x = prev_x;
      p->work[3] = n;
    }
  }
}

// 0x0808B5E4
static void OmegaZeroRock_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static bool8 FUN_0808b5e8(OmegaZeroRock* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    OmegaZeroRock_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void nop_0808b704(OmegaZeroRock*);

static const OmegaZeroRockFunc sOmegaZeroRockUpdates1[1] = {
    nop_0808b704,
};

static void OmegaZeroRock_Mode0(OmegaZeroRock*);

static const OmegaZeroRockFunc sOmegaZeroRockUpdates2[1] = {
    OmegaZeroRock_Mode0,
};

static const HitboxDef sOmegaZeroRockHitboxDefs[2] = {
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
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
     },
};

static const u8 sOmegaZeroRockInitModes[2] = {0, 0};

static const MotionID sOmegaZeroRockMotions[3] = {
    MOTION(OM237_ROCK, 1),
    MOTION(OM237_ROCK, 2),
    MOTION(OM237_ROCK, 3),
};

static void OmegaZeroRock_Init(OmegaZeroRock* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sOmegaZeroRockInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sOmegaZeroRockHitboxDefs, 5, OmegaZeroRock_OnHit);
  OmegaZeroRock_Update(p);
}

static void OmegaZeroRock_Update(OmegaZeroRock* p) {
  bool8 killed = FUN_0808b5e8(p);
  if (!killed) {
    (sOmegaZeroRockUpdates1[p->mode[1]])(p);
    (sOmegaZeroRockUpdates2[p->mode[1]])(p);
  }
}

static void OmegaZeroRock_Die(OmegaZeroRock* p) {
  PlaySound(SE_UNK_41);
  FUN_080b7ffc((Entity*)p, &p->pos, (MotionID*)sOmegaZeroRockMotions, 3);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static void nop_0808b704(OmegaZeroRock* p) {}

// 落ちてきて, 16 フレーム後に 3 個目でなければ次の岩を降らせ, 地形に当たったら砕ける
static void OmegaZeroRock_Mode0(OmegaZeroRock* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->work[2] = 16;
      SetSpriteAnimation(p, MOTION(OM237_ROCK, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[2] != 0) {
        if (--p->work[2] == 0 && p->work[3] <= 1) CreateOzChargeSaberRock(UNK_COORD(p)->x, p->work[3] + 1);
      } else if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}
