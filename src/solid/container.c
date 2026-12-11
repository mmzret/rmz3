#include "entity_pool.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "pickup.h"
#include "solid.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/broken_part.h"
#include "world.h"

// ゼロが壊すとアイテムとかディスクが出る箱

static const HitboxDef sSolid35HitboxDef;
static const BrokenPartDef sSolid35BrokenParts[4];
static const Rect sSolid35Size;

static void Container_Init(Solid* p);
static void Solid35_Update(Solid* p);
static void Solid35_Die(Solid* p);

const SolidRoutine gContainerRoutine = {
    [ENTITY_INIT] = Container_Init,
    [ENTITY_UPDATE] = Solid35_Update,
    [ENTITY_DIE] = Solid35_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void Container_Init(Solid* p) {
  const s32 n = OM226_CRASH_CONTAINER + p->work[0];
  LOAD_OBJECT_GRAPHIC(n);

  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM226_CRASH_CONTAINER, 0));
  SET_FACING(p, FALSE);
  INIT_BODY(p, &sSolid35HitboxDef, 6, NULL);
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sSolid35Size;
  p->physicsAttr = SHAPE_BLOCK;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);

  if (Collision_GetAttrAt(p->pos.x - PIXEL(12), p->pos.y) != 0) {
    p->pos.x += (Collision_PushOutRight(p->pos.x - PIXEL(12), p->pos.y) - PIXEL(1));
  }
  if (Collision_GetAttrAt(p->pos.x + PIXEL(12), p->pos.y) != 0) {
    p->pos.x += Collision_PushOutLeft(p->pos.x + PIXEL(12), p->pos.y) + PIXEL(1);
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid35_Update(p);
}

static void Solid35_Update(Solid* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    Solid35_Die(p);
    return;
  }
  UpdateSpriteAnimation(p);
}

static void FUN_080dc434(Solid* p);
static void FUN_080dc524(Solid* p);

static void Solid35_Die(Solid* p) {
  static const SolidFunc sSolid35Deads[2] = {
      FUN_080dc434,
      FUN_080dc524,
  };

  if (p->mode[2] == 0) {
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    EXIT_BODY(p);
    p->flags2 &= ~ENTI_PHYSICS;
  }
  (sSolid35Deads[p->mode[1]])(p);
}

static void FUN_080dc434(Solid* p) {
  DiskNOu8 diskNo;
  Coords32 c;

  c.x = p->pos.x - PIXEL(4);
  c.y = p->pos.y - PIXEL(15);
  CreateBrokenPart(&c, &sSolid35BrokenParts[0], 0, 0);
  c.x = p->pos.x + PIXEL(8);
  c.y = p->pos.y - PIXEL(15);
  CreateBrokenPart(&c, &sSolid35BrokenParts[1], 0, 0);
  c.x = p->pos.x - PIXEL(4);
  c.y = p->pos.y + PIXEL(1);
  CreateBrokenPart(&c, &sSolid35BrokenParts[2], 0, 0);
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(12);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  if (p->pos.y > gWorld.sea) {
    PlaySound(SE_UNK_31);
  } else {
    PlaySound(SE_ENEMY_EXPLODE);
  }

  diskNo = p->work[1];
  if (diskNo < 180) {
    CreateMapDisk(diskNo, &p->pos, 1);
  } else if (diskNo == 254) {
    TryDropItem(4, &p->pos);
  }
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void FUN_080dc524(Solid* p) {
  DiskNOu8 diskNo;
  Coords32 c;

  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM226_CRASH_CONTAINER, 2));
    p->work[2] = 32;
    CreateBrokenPart(&p->pos, &sSolid35BrokenParts[3], 0, 0);
    p->mode[2]++;
  }

  UpdateSpriteAnimation(p);
  p->work[2]--;
  if (p->work[2] == 0xFF) {
    c.x = p->pos.x + PIXEL(11);
    c.y = p->pos.y - PIXEL(9);
    CreateBrokenPart(&c, &sSolid35BrokenParts[0], 0, 0);
    c.x = p->pos.x + PIXEL(23);
    c.y = p->pos.y - PIXEL(9);
    CreateBrokenPart(&c, &sSolid35BrokenParts[1], 0, 0);
    c.x = p->pos.x - PIXEL(4);
    c.y = p->pos.y + PIXEL(1);
    CreateBrokenPart(&c, &sSolid35BrokenParts[2], 0, 0);
    c.x = p->pos.x + PIXEL(10);
    c.y = p->pos.y - PIXEL(8);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    if (p->pos.y > gWorld.sea) {
      PlaySound(SE_UNK_31);
    } else {
      PlaySound(SE_ENEMY_EXPLODE);
    }

    diskNo = p->work[1];
    if (diskNo < 180) {
      CreateMapDisk(diskNo, &p->pos, 1);
    } else if (diskNo == 254) {
      TryDropItem(4, &p->pos);
    }
    p->flags &= ~DISPLAY;
    SET_SOLID_ROUTINE(p, ENTITY_EXIT);
  }
}

static const HitboxDef sSolid35HitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  damage : 0,
  attr : {hurtMask : 0xFFFFFFFF},
  hitzone : 1,
  hardness : HARDNESS_B3,
  remaining : 0,
  range : {PIXEL(0), -PIXEL(10), PIXEL(24), PIXEL(24)},
};

static const BrokenPartDef sSolid35BrokenParts[4] = {
    {
     m : MOTION(OM226_CRASH_CONTAINER,   3),
     lifetime : 0xFF,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK | BROKEN_PART_IGNORE_METTAUR,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1.5), PIXEL(-5)},
     velocityRandMask : {0xFF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(4), PIXEL(4)},
     },
    {
     m : MOTION(OM226_CRASH_CONTAINER,                                  4),
     lifetime : 0xFF,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK | BROKEN_PART_IGNORE_METTAUR,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(-1.5), PIXEL(-5)},
     velocityRandMask : {0xFF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(4), PIXEL(4)},
     },
    {
     m : MOTION(OM226_CRASH_CONTAINER,    5),
     lifetime : 0xFF,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK | BROKEN_PART_IGNORE_METTAUR,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(0.5), PIXEL(-6)},
     velocityRandMask : {0xFF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(4), PIXEL(4)},
     },
    {
     m : MOTION(OM226_CRASH_CONTAINER, 1),
     lifetime : 0x20,
     flags : BROKEN_PART_THROUGH_WALLS | BROKEN_PART_IGNORE_METTAUR,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(0.5)},
     velocityRandMask : {0, 0},
     accel : {PIXEL(-0.032), PIXEL(-0.016)},
     wallCheckDist : {PIXEL(0), PIXEL(0)},
     },
};

static const Rect sSolid35Size = {PIXEL(0), PIXEL(-10), PIXEL(24), PIXEL(24)};
