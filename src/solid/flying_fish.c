#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "motion.h"
#include "pickup.h"
#include "random.h"
#include "solid.h"
#include "stagerun.h"
#include "vfx.h"

// 改造カードでベースに出現するトビウオ
typedef struct FlyingFish {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  s32 waterY;         // 0xB8, 跳ねた水面より少し下の高さ, 落ちてここを越えたら水に戻ったとみなす
  u8 unk_bc[8];       // 0xBC
} FlyingFish;
static_assert(sizeof(FlyingFish) == sizeof(Solid));

// Entity.work[0]
#define FLYING_FISH_MANAGER 0
#define FLYING_FISH_MAIN 1

static const HitboxDef sFlyingFishHitboxDefs[2];

static void FlyingFish_Init(FlyingFish* p);
static void FlyingFish_Update(FlyingFish* p);
static void FlyingFish_Die(FlyingFish* p);

const SolidRoutine gFlyingFishRoutine = {
    [ENTITY_INIT] = (void*)FlyingFish_Init,
    [ENTITY_UPDATE] = (void*)FlyingFish_Update,
    [ENTITY_DIE] = (void*)FlyingFish_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080DC768
static void CreateFlyingFish(Entity* e) {
  FlyingFish* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_FLYING_FISH);
    p->owner = e;
    p->pos = e->pos;
    p->work[0] = FLYING_FISH_MAIN, p->work[1] = 0;
  }
}

static void FlyingFish_InitManager(FlyingFish* p);
static void FlyingFish_InitMain(FlyingFish* p);

static void FlyingFish_Init(FlyingFish* p) {
  if (p->work[0] == FLYING_FISH_MANAGER) {
    FlyingFish_InitManager(p);  // spawner
  } else {
    FlyingFish_InitMain(p);  // spawned fish
  }
}

static void FlyingFish_UpdateManager(FlyingFish* p);
static void FlyingFish_UpdateMain(FlyingFish* p);

static void FlyingFish_Update(FlyingFish* p) {
  if (p->work[0] == FLYING_FISH_MANAGER) {
    FlyingFish_UpdateManager(p);
  } else {
    FlyingFish_UpdateMain(p);
  }
}

static void FlyingFish_DieManager(FlyingFish* p);
static void FlyingFish_DieMain(FlyingFish* p);

static void FlyingFish_Die(FlyingFish* p) {
  if (p->work[0] == FLYING_FISH_MANAGER) {
    FlyingFish_DieManager(p);
  } else {
    FlyingFish_DieMain(p);
  }
}

// 0x080DC81C
static void FlyingFish_InitManager(FlyingFish* p) {
  if (!FLAG(gSystemSaveData.flags, MOD_FLYING_FISH)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->work[2] = 0, p->work[3] = 30;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  FlyingFish_Update(p);
}

static void FlyingFish_UpdateManager(FlyingFish* p) {
  if ((--p->work[3]) == 0xFF) {
    CreateFlyingFish((void*)p);
    p->work[3] = (RANDOM(gRng) & 0x1F) + 8;
  }
  if (p->work[2] > 30) p->work[2] = 0;
}

static void FlyingFish_DieManager(FlyingFish* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

// 水に戻られずに続けて 30 匹倒すと, 次は大きなトビウオが跳ねる
static void FlyingFish_InitMain(FlyingFish* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  if (((Entity*)p->owner)->work[2] == 30) {
    EnableSpriteAnimation_Affine(p);
    (p->spr).mag.x = Q8(2), (p->spr).mag.y = Q8(2);
    p->pos.x -= PIXEL(32);
    p->waterY = p->pos.y + PIXEL(16);
    VELOCITY(p)->x = -PIXEL(2);
    VELOCITY(p)->y = -(((RANDOM(gRng) & 3) + 24) * 64);
    p->work[1] = 1;
    ((Entity*)p->owner)->work[2]++;
  } else {
    EnableSpriteAnimation_Normal(p);
    p->pos.x += RANDOM(gRng) & 0x1FFF;
    p->waterY = p->pos.y + PIXEL(16);
    VELOCITY(p)->x = -PIXEL(0.75) - (RANDOM(gRng) & 0x3F);
    VELOCITY(p)->y = -(((RANDOM(gRng) & 3) + 24) * 64);
    INIT_BODY(p, sFlyingFishHitboxDefs, 2, NULL);
  }
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM230_FLYING_FISH, 0));
  SET_FACING(p, FALSE);
  FlyingFish_Update(p);
}

// 跳ねて水に戻るまで動かす, 大きいトビウオは跳ねた頂点でアイテムを落とす
static void FlyingFish_UpdateMain(FlyingFish* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    FlyingFish_Die(p);
    return;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  switch (p->mode[1]) {
    case 0: {
      if (VELOCITY(p)->y > -(PIXEL(1) / 4)) {
        SetSpriteAnimation(p, MOTION(OM230_FLYING_FISH, 1));
        UpdateSpriteAnimation(p);
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM230_FLYING_FISH, 2));
        UpdateSpriteAnimation(p);
        if (p->work[1] != 0) {
          p->spr.oam.priority = 1;
          CreatePickupItem(4, &p->pos, 0);
        }
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (p->pos.y > p->waterY) {
        PlaySound(SE_WATER_SURFACE);
        if (p->work[1] == 0) {
          ((Entity*)p->owner)->work[2] = 0;
        }
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 0x080DCB80
static void FlyingFish_DieMain(FlyingFish* p) {
  Camera* cam;
  if (p->mode[1] == 0) {
    Entity* q;
    SetSpriteAnimation(p, MOTION(OM230_FLYING_FISH, 0));
    VELOCITY(p)->x = PIXEL(7) / 4;
    VELOCITY(p)->y = -PIXEL(4);
    p->work[2] = 0;
    q = p->owner;
    q->work[2]++;
    EXIT_BODY(p);
    p->mode[1]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  p->work[2]++;
  if (p->work[2] & 1) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
  }
  cam = CAM;
  if (p->pos.x > (cam->pos.x + PIXEL(136) - 1)) {
    SET_SOLID_ROUTINE(p, ENTITY_EXIT);
  }
}

static const HitboxDef sFlyingFishHitboxDefs[2] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x02,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x02,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
};
