#include "entity_pool.h"
#include "game/disk_analysis.h"
#include "global.h"
#include "pickup.h"
#include "stagerun.h"
#include "world.h"

/*
  マップ上に存在するアイテムとしてのシークレットディスク
*/

static const HitboxDef sMapDiskHitboxDef;

bool8 CreateSmallNumber(s32 x, s32 y, u8 value);

static TileAttr MapDisk_GetAttrAt(s32 x, s32 y);
static s32 MapDisk_FindFloorY(s32 x, s32 y);
static s32 MapDisk_FindCeilingY(s32 x, s32 y);
static s32 MapDisk_GetConveyorSpeedAt(s32 x, s32 y);

static void PickupDisk_OnHit(HitboxBody*, Coords32*, Coords32*);

static void MapDisk_Init(Pickup*);
static void MapDisk_Update(Pickup*);
static void MapDisk_Die(Pickup*);

const PickupRoutine gPickupDiskRoutine = {
    [ENTITY_INIT] = (PickupFunc)MapDisk_Init,
    [ENTITY_UPDATE] = (PickupFunc)MapDisk_Update,
    [ENTITY_DIE] = (PickupFunc)MapDisk_Die,
    [ENTITY_DISAPPEAR] = (PickupFunc)DeletePickup,
    [ENTITY_EXIT] = (PickupFunc)DeleteEntity,
};

/**
 * @param diskNo シークレットディスクの番号　（1オリジン)
 */
Entity* CreateMapDisk(DiskNOu8 diskNo, Coords32* _c, u8 r2) {
  Coords32 c = {_c->x, _c->y};

  Pickup* p = AllocEntityLast(gPickupHeaderPtr);
  if (p != NULL) {
    INIT_ITEM_ROUTINE(p, ITEM_DISK);
    if (p->work[1] >= 2) {
      p->pos.x = c.x;
      p->pos.y = MapDisk_FindFloorY(c.x, c.y);
    } else if (MapDisk_GetAttrAt(c.x, c.y) != 0) {
      p->pos.y = MapDisk_FindFloorY(c.x, c.y);
      if (p->pos.y > c.y) {
        p->pos.y = MapDisk_FindCeilingY(c.x, c.y);
      }
      p->pos.x = c.x;
    } else {
      p->pos.x = c.x;
      p->pos.y = c.y;
    }
    p->work[0] = diskNo, p->work[1] = r2;
  }
  return (Entity*)p;
}

static void MapDisk_Init(Pickup* p) {
  MotionID m;
  if (IS_DISK_UNLOCKED(gStageDiskManager.disk, p->work[0] - 1)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ITEM_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  EnableSpriteAnimation_Normal(p);
  m = MOTION(OM176_RESULT_DISK, 11) + (((u16)gSystemSaveData.disk) << 8);
  SetSpriteAnimation(p, m);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sMapDiskHitboxDef, 64, PickupDisk_OnHit);
  p->y = p->pos.y;
  p->z = NULL;

  if (p->work[1] >= 2) {
    VELOCITY(p)->y = PIXEL(0);
  } else {
    VELOCITY(p)->y = -PIXEL(4);
  }
  *((u16*)&p->work[2]) = 360;
  SET_ITEM_ROUTINE(p, ENTITY_UPDATE);
  MapDisk_Update(p);
}

// ゼロが拾うとディスクを手に入れて消え, それまでは落下してコンベアに流される, 時間切れか画面から離れると消える
static void MapDisk_Update(Pickup* p) {
  s32 y;
  s32 speed;
  UpdateSpriteAnimation(p);
  if (p->work[1] == 0) {
    (*(u16*)&p->work[2])--;
    if (*(u16*)&p->work[2] < 60) {
      if (*(u16*)&p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
    }
  }

  if (((p->body).status & BODY_STATUS_HIT) && (p->z != NULL)) {
    SecretDisk_GetInStageRun(p->work[0] - 1);
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_ITEM_ROUTINE(p, ENTITY_DIE);
    MapDisk_Die(p);
    return;
  }

  if (((p->work[2] == 0) && (p->work[3] == 0)) || Camera_GetDistance(CAM, &p->pos) > PIXEL(128)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ITEM_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->mode[1] == 0) {
    s32 floorY;
    if (p->pos.y >= p->y && MapDisk_GetAttrAt(p->pos.x, p->pos.y) != 0) {
      floorY = MapDisk_FindFloorY(p->pos.x, p->pos.y);
      p->pos.y = floorY;
      VELOCITY(p)->y = 0;
      p->mode[1]++;
    } else if (MapDisk_GetAttrAt(p->pos.x, p->y) != 0) {
      floorY = MapDisk_FindFloorY(p->pos.x, p->y);
      if (floorY < p->pos.y - PIXEL(7)) {
        p->y = MapDisk_FindCeilingY(p->pos.x, p->y);
      }
    }
    p->pos.y += VELOCITY(p)->y;
    if (VELOCITY(p)->y < PIXEL(7)) {
      VELOCITY(p)->y += PIXEL(0.25);
    }
    return;
  }

  y = MapDisk_FindFloorY(p->pos.x, p->pos.y);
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
  speed = MapDisk_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4));
  if (speed != 0 && MapDisk_GetAttrAt(p->pos.x + speed, p->pos.y - PIXEL(4)) == 0) {
    p->pos.x += speed;
  }
}

static void MapDisk_Die(Pickup* p) {
  const bool8 ok = CreateSmallNumber(p->pos.x, p->pos.y, p->work[0]);
  if (ok) {
    PlaySound(SE_GAIN_DISK);
    SET_ITEM_ROUTINE(p, ENTITY_EXIT);
  }
}

// 0x080E1344
static void PickupDisk_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Pickup* p = (Pickup*)body->owner;
  Entity* q = (Entity*)body->opponent->owner;
  if (q->kind == ENTITY_PLAYER) p->z = (Player*)q;
}

// ディスクの左右の端 (中心から 7 ピクセル) の 2 点で地形を調べる
static TileAttr MapDisk_GetAttrAt(s32 x, s32 y) { return (Collision_GetAttrAt(x - PIXEL(7), y) | Collision_GetAttrAt(x + PIXEL(7), y)); }

static s32 MapDisk_FindFloorY(s32 x, s32 y) {
  s32 y1 = Collision_FindFloorY(x - PIXEL(7), y);
  s32 y2 = Collision_FindFloorY(x + PIXEL(7), y);
  return (y1 < y2) ? y1 : y2;
}

static s32 MapDisk_FindCeilingY(s32 x, s32 y) {
  s32 y1 = Collision_FindCeilingY(x - PIXEL(7), y);
  s32 y2 = Collision_FindCeilingY(x + PIXEL(7), y);
  return (y1 > y2) ? y1 : y2;
}

// 左右 7 ピクセルの 2 点のコンベアの速さ, 向きが逆なら 0, 同じ向きなら速い方
static s32 MapDisk_GetConveyorSpeedAt(s32 x, s32 y) {
  s32 y1 = Collision_GetConveyorSpeedAt(x - PIXEL(7), y);
  s32 y2 = Collision_GetConveyorSpeedAt(x + PIXEL(7), y);
  if (((y1 < 0) && (y2 > 0)) || ((y1 > 0) && (y2 < 0))) {
    return 0;
  }
  if (((y1 < 0) && (y1 < y2)) || ((y1 > 0) && (y1 > y2))) {
    return y1;
  }
  return y2;
}

static const HitboxDef sMapDiskHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 255,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(16)},
};
