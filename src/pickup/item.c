#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "messages.h"
#include "msg_window.h"
#include "pickup.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "world.h"

static const MotionID sMapItemMotions[ITEM_COUNT];
static const HitboxDef sMapItemHitboxDef;
static void MapItem_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void MapItem_Init(Pickup* p);
static void MapItem_Update(Pickup* p);
static void MapItem_Die(Pickup* p);

const PickupRoutine gPickupItemRoutine = {
    [ENTITY_INIT] = (PickupFunc)MapItem_Init,
    [ENTITY_UPDATE] = (PickupFunc)MapItem_Update,
    [ENTITY_DIE] = (PickupFunc)MapItem_Die,
    [ENTITY_DISAPPEAR] = (PickupFunc)DeletePickup,
    [ENTITY_EXIT] = (PickupFunc)DeleteEntity,
};

// アイテムを生成する, 地形に埋まる位置なら床か天井へずらす
// dropType 0 は時間が経つと点滅して消え, 1 は消えずに残り, 2 以上は跳ねずに床へ置かれる
Entity* CreatePickupItem(u8 itemID, Coords32* _c, u8 dropType) {
  Coords32 c = {_c->x, _c->y};
  Pickup* p;
  if (gPickupHeaderPtr->remaining <= 2) {
    return NULL;
  }
  p = AllocEntityLast(gPickupHeaderPtr);
  if (p != NULL) {
    INIT_ITEM_ROUTINE(p, ITEM_GENERAL);
    if (p->work[1] >= 2) {
      p->pos.x = c.x;
      p->pos.y = Collision_FindFloorY(c.x, c.y);
    } else if (Collision_GetAttrAt(c.x, c.y) != 0) {
      p->pos.y = Collision_FindFloorY(c.x, c.y);
      if (p->pos.y > c.y) {
        p->pos.y = Collision_FindCeilingY(c.x, c.y);
      }
      p->pos.x = c.x;
    } else {
      p->pos.x = c.x;
      p->pos.y = c.y;
    }
    p->work[0] = itemID, p->work[1] = dropType;
  }
  return (Entity*)p;
}

// 取得済みのサブタンクは出さずに消す
static void MapItem_Init(Pickup* p) {
  MotionID m;
  const u8 itemID = p->work[0];
  if (itemID == ITEM_SUBTANK1 || itemID == ITEM_SUBTANK2) {
    if ((&ZERO_B4(pZero2)->status)->subtankHP[(itemID == ITEM_SUBTANK2) ? 1 : 0] != 0xFF) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ITEM_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    LOAD_OBJECT_GRAPHIC(OM229_SUBTANK);
  }

  m = sMapItemMotions[p->work[0]];
  if (p->work[0] <= ITEM_LIFE_L) {
    m += gSystemSaveData.lifeEnergy << 8;
  } else if (p->work[0] <= ITEM_EC_L) {
    m += gSystemSaveData.crystal << 8;
  } else if (p->work[0] == ITEM_EXLIFE) {
    m += gSystemSaveData.zPanel << 8;
  }
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, m);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sMapItemHitboxDef, 64, MapItem_OnHit);
  p->y = p->pos.y;
  p->z = NULL;
  if (p->work[1] >= 2) {
    VELOCITY(p)->y = PIXEL(0);
  } else {
    VELOCITY(p)->y = -PIXEL(4);
  }
  p->work[2] = 240;
  SET_ITEM_ROUTINE(p, ENTITY_UPDATE);
  MapItem_Update(p);
}

// ゼロが拾うと種類ごとの効果を与えて消え, それまでは落下してコンベアに流される
static void MapItem_Update(Pickup* p) {
  s32 y;
  s32 speed;
  UpdateSpriteAnimation(p);
  if (p->work[1] == 0) {
    p->work[2]--;
    if (p->work[2] < 60) {
      if (p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
    }
  }

  if (((p->body).status & BODY_STATUS_HIT) && (p->z != NULL)) {
    if (p->work[0] == ITEM_LIFE_S) {
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) gLifeRecoverAmount += 16;
      gLifeRecoverAmount += 16;
    } else if (p->work[0] == ITEM_LIFE_M) {
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) gLifeRecoverAmount += 32;
      gLifeRecoverAmount += 32;
    } else if (p->work[0] == ITEM_LIFE_L) {
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) gLifeRecoverAmount += 256;
      gLifeRecoverAmount += 256;
    } else if (p->work[0] == ITEM_EC_S) {
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) gECrystalGainAmount += 4;
      gECrystalGainAmount += 4;
    } else if (p->work[0] == ITEM_EC_L) {
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) gECrystalGainAmount += 16;
      gECrystalGainAmount += 16;
    } else if (p->work[0] == ITEM_EXLIFE) {
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) {
        if ((gScore.total)->extraLife < 9) (gScore.total)->extraLife++;
      }
      if ((gScore.total)->extraLife < 9) (gScore.total)->extraLife++;
      PlaySound(SE_NOTIFICATION);
    } else if (p->work[0] == ITEM_SUBTANK1) {
      (&ZERO_B4(pZero2)->status)->subtankHP[0] = 0;
      MsgWin_Show(MSG_GOT_SUBTANK, 90);
    } else if (p->work[0] == ITEM_SUBTANK2) {
      (&ZERO_B4(pZero2)->status)->subtankHP[1] = 0;
      MsgWin_Show(MSG_GOT_SUBTANK, 90);
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ITEM_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->work[2] == 0 || Camera_GetDistance(CAM, &p->pos) > PIXEL(128)) {
    SET_ITEM_ROUTINE(p, ENTITY_DIE);
  }

  if (p->mode[1] == 0) {
    s32 floorY;
    if (p->pos.y >= p->y && Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
      floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->pos.y = floorY;
      VELOCITY(p)->y = 0;
      p->mode[1]++;
    } else if (Collision_GetAttrAt(p->pos.x, p->y) != 0) {
      floorY = Collision_FindFloorY(p->pos.x, p->y);
      if (floorY < p->pos.y - PIXEL(7)) {
        p->y = Collision_FindCeilingY(p->pos.x, p->y);
      }
    }
    p->pos.y += VELOCITY(p)->y;
    if (VELOCITY(p)->y < PIXEL(7)) {
      VELOCITY(p)->y += PIXEL(0.25);
    }
    return;
  }

  y = Collision_FindFloorY(p->pos.x, p->pos.y);
  if (y < p->pos.y) {
    p->pos.y = y;
    VELOCITY(p)->y = 0;
  } else if (y > p->pos.y) {
    if (VELOCITY(p)->y == 0) {
      if (y > p->pos.y + PIXEL(7)) {
        VELOCITY(p)->y = 64;
        p->pos.y += 64;
      } else {
        p->pos.y = y;
      }
    } else {
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.25);
      }
      p->pos.y += VELOCITY(p)->y;
    }
  }
  speed = Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4));
  if (speed != 0 && Collision_GetAttrAt(p->pos.x + speed, p->pos.y - PIXEL(4)) == 0) {
    p->pos.x += speed;
  }
}

static void MapItem_Die(Pickup* p) {
  p->flags &= ~DISPLAY;
  SET_ITEM_ROUTINE(p, ENTITY_EXIT);
}

static void MapItem_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Pickup* p = (Pickup*)body->owner;
  Entity* q = body->opponent->owner;
  if (q->kind == ENTITY_PLAYER) {
    p->z = (void*)q;
  }
}

static const MotionID sMapItemMotions[ITEM_COUNT] = {
    MOTION(OM167_LIFE_ENERGY, 0),
    MOTION(OM167_LIFE_ENERGY, 1),
    MOTION(OM167_LIFE_ENERGY, 2),
    MOTION(OM170_ECRYSTAL, 3),
    MOTION(OM170_ECRYSTAL, 4),
    MOTION(OM173_EXLIFE, 9),
    MOTION(OM176_RESULT_DISK, 11),
    MOTION(OM229_SUBTANK, 0),
    MOTION(OM229_SUBTANK, 0),
};

static const HitboxDef sMapItemHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 255,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), -PIXEL(6), PIXEL(12), PIXEL(12)},
};
