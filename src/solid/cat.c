#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "mod.h"
#include "motion.h"
#include "random.h"
#include "solid.h"
#include "tile.h"
#include "world.h"

// 改造カードで出現する猫
typedef struct Cat {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 home;      // 0xB4, 床に立たせた出現位置, 茶トラはここから左右 64 ピクセルの範囲を歩く
  u8 unk_bc[8];       // 0xBC
} Cat;
static_assert(sizeof(Cat) == sizeof(Solid));

static void Cat_Init(Cat* p);
static void Cat_Update(Cat* p);
static void Cat_Die(Cat* p);

const SolidRoutine gCatRoutine = {
    [ENTITY_INIT] = (void*)Cat_Init,
    [ENTITY_UPDATE] = (void*)Cat_Update,
    [ENTITY_DIE] = (void*)Cat_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void Cat_InitOrange(Cat* p);
static void Cat_InitTabby(Cat* p);

static void Cat_Init(Cat* p) {
  u8 enabled;
  if (p->work[0] == 0) {
    enabled = FLAG(gSystemSaveData.flags, MOD_ORANGE_CAT);
  } else {
    enabled = FLAG(gSystemSaveData.flags, MOD_TABBY_CAT);
  }
  if (!enabled) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->work[0] == 0) {
    Cat_InitOrange(p);
  } else {
    Cat_InitTabby(p);
  }
}

static void Cat_UpdateOrange(Cat* p);
static void Cat_UpdateTabby(Cat* p);

static void Cat_Update(Cat* p) {
  if (p->work[0] == 0) {
    Cat_UpdateOrange(p);
  } else {
    Cat_UpdateTabby(p);
  }
}

static void Cat_Die(Cat* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

// 床に立たせ, 最初に右と左のどちらへ歩き出すかをランダムに決める
static void Cat_InitOrange(Cat* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (RANDOM(gRng) & 1) {
    SetSpriteAnimation(p, MOTION(OM216_CAT_1, 2));
    SET_FACING(p, FALSE);
    p->mode[1] = 2;
    p->work[3] = 1;
  } else {
    SetSpriteAnimation(p, MOTION(OM216_CAT_1, 3));
    SET_FACING(p, FALSE);
    p->mode[1] = 0;
    p->work[3] = 0;
  }
  p->renderPrio = 29;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(1);
  p->home.x = p->pos.x;
  p->home.y = p->pos.y;
  Cat_Update(p);
}

// 床に立たせ, 左右の向きはランダムに決める
static void Cat_InitTabby(Cat* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM217_CAT_2, 0));
  SET_FACING(p, RANDOM(gRng) & 1);
  p->renderPrio = 29;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(1);
  p->home.x = p->pos.x;
  p->home.y = p->pos.y;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Cat_Update(p);
}

// 出現位置から左右 64 ピクセルの範囲で, 歩いては座るを繰り返す
static void Cat_UpdateOrange(Cat* p) {
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      if (!IsSpriteAnimEnd(p)) {
        break;
      }
      if ((p->work[3] == 0) && (RANDOM(gRng) & 1)) {
        SetSpriteAnimation(p, MOTION(OM216_CAT_1, 1));
        p->work[3]++;
        p->mode[1] = 3;
      } else {
        SetSpriteAnimation(p, MOTION(OM216_CAT_1, 0));
        p->work[3] = 0;
        p->mode[1]++;
      }
      UpdateSpriteAnimation(p);
      p->work[2] = (RANDOM(gRng) & 0x3F) + 40;
      break;
    }
    case 1: {
      p->pos.x += 192;
      if ((--p->work[2] == 255) || (p->pos.x > p->home.x + PIXEL(64)) || (Collision_GetAttrAt(p->pos.x + PIXEL(12), p->pos.y - PIXEL(8)) != 0)) {
        SetSpriteAnimation(p, MOTION(OM216_CAT_1, 2));
        UpdateSpriteAnimation(p);
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (!IsSpriteAnimEnd(p)) {
        break;
      }
      if ((p->work[3] == 0) && (RANDOM(gRng) & 1)) {
        SetSpriteAnimation(p, MOTION(OM216_CAT_1, 0));
        p->mode[1] = 1;
        p->work[3]++;
      } else {
        SetSpriteAnimation(p, MOTION(OM216_CAT_1, 1));
        p->work[3] = 0;
        p->mode[1]++;
      }
      UpdateSpriteAnimation(p);
      p->work[2] = (RANDOM(gRng) & 0x3F) + 40;
      break;
    }
    case 3: {
      p->pos.x -= 192;
      if ((--p->work[2] == 255) || (p->pos.x < p->home.x - PIXEL(64)) || (Collision_GetAttrAt(p->pos.x - PIXEL(12), p->pos.y - PIXEL(8)) != 0)) {
        SetSpriteAnimation(p, MOTION(OM216_CAT_1, 3));
        UpdateSpriteAnimation(p);
        p->mode[1] = 0;
      }
      break;
    }
  }
}

// 動きを1回終えたら, ランダムな時間待ってからもう一度動く
static void Cat_UpdateTabby(Cat* p) {
  UpdateSpriteAnimation(p);
  if (p->mode[1] != 0) {
    if (--p->work[2] == 255) {
      SetSpriteAnimation(p, MOTION(OM217_CAT_2, 0));
      p->mode[1] = 0;
    }
  } else if (IsSpriteAnimEnd(p)) {
    p->work[2] = (RANDOM(gRng) & 0x7F) + 64;
    p->mode[1]++;
  }
}
