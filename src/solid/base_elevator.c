#include "entity_pool.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "palette_animation.h"
#include "player.h"
#include "player/zero.h"
#include "solid.h"
#include "stagerun.h"
#include "world.h"

enum ElevatorSkin {
  ELEVATOR_DEFAULT,
  ELEVATOR_WOOD,
  ELEVATOR_MMX,
};

typedef struct RBaseElevator {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 origin;    // 0xB4, 0 階にいるときの座標, 階が 1 増えるごとに 160 ピクセル下がる
  u8 unk_bc;          // 0xBC
  u8 skin;            // 0xBD, see ElevatorSkin
  SoundIDs16 se;      // 0xBE
  u8 minLevel;        // 0xC0, 上ボタンで上がれる一番上の階
  u8 maxLevel;        // 0xC1, 下ボタンで下がれる一番下の階
  u8 animPalID;       // 0xC2, MMX の見た目の子がパレットアニメーションを当てる自分のパレット番号
  u8 unk_c3;          // 0xC3
} RBaseElevator;
static_assert(sizeof(RBaseElevator) == sizeof(Solid));

#define level work[1]

static const HitboxDef sRBaseElevatorHitboxDefs[2];
static const Rect sRBaseElevatorSize;
static const Rect sRBaseElevatorChildSize;
static const MotionID sRBaseElevatorMotions[6];

static void RBaseElevator_Init(RBaseElevator* p);
void RBaseElevator_Update(RBaseElevator* p);
static void RBaseElevator_Die(RBaseElevator* p);
static void RBaseElevator_Disappear(RBaseElevator* p);

const SolidRoutine gRBaseElevatorRoutine = {
    [ENTITY_INIT] = (void*)RBaseElevator_Init,
    [ENTITY_UPDATE] = (void*)RBaseElevator_Update,
    [ENTITY_DIE] = (void*)RBaseElevator_Die,
    [ENTITY_DISAPPEAR] = (void*)RBaseElevator_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Solid* CreateRBaseElevator(u8 lv) {
  RBaseElevator* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_BASE_ELEVATOR);
    p->work[0] = 0;
    p->level = lv;
    p->skin = gSystemSaveData.elevator;
  }
  return (void*)p;
}

// 0x080CFC40
static void CreateRBaseElevatorChild(Entity* e, u8 r1, u8 lv) {
  RBaseElevator* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_BASE_ELEVATOR);
    p->owner = e;
    p->work[0] = r1;
    p->level = lv;
  }
}

static void RBaseElevator_InitMain(RBaseElevator* p);
static void RBaseElevator_InitChild(RBaseElevator* p);
static void RBaseElevator_UpdateMain(RBaseElevator* p);
static void RBaseElevator_UpdateChild(RBaseElevator* p);
static void RBaseElevator_Wait(RBaseElevator* p);
static void RBaseElevator_Move(RBaseElevator* p);

static void RBaseElevator_Init(RBaseElevator* p) {
  if (p->work[0] != 0) {
    RBaseElevator_InitChild(p);
    return;
  }
  RBaseElevator_InitMain(p);
}

void RBaseElevator_Update(RBaseElevator* p) {
  if (p->work[0] != 0) {
    RBaseElevator_UpdateChild(p);
  } else {
    RBaseElevator_UpdateMain(p);
  }
}

static void RBaseElevator_Die(RBaseElevator* p) {
  if (p->work[0] == 0) {
    if (p->se != MUS_NONE) {
      StopSound(p->se);
      p->se = MUS_NONE;
    }
  }
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void RBaseElevator_Disappear(RBaseElevator* p) {
  if (p->work[0] == 0) {
    if (p->se != MUS_NONE) {
      StopSound(p->se);
      p->se = MUS_NONE;
    }
  }
  DeleteSolid((void*)p);
}

// 0x080CFD4C
static void RBaseElevator_InitMain(RBaseElevator* p) {
  if (p->skin == ELEVATOR_DEFAULT) LOAD_OBJECT_GRAPHIC(OM115_ELEVATOR);
  if (p->skin == ELEVATOR_WOOD) LOAD_OBJECT_GRAPHIC(OM137_ELEVATOR_WOOD);
  if (p->skin == ELEVATOR_MMX) LOAD_OBJECT_GRAPHIC(OM138_ELEVATOR_MMX);

  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sRBaseElevatorSize;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  INIT_BODY(p, sRBaseElevatorHitboxDefs, 0, NULL);
  (p->origin).x = PIXEL(1616), (p->origin).y = PIXEL(608);
  p->pos.x = (p->origin).x;
  p->pos.y = (p->origin).y + p->level * PIXEL(160);

  p->se = MUS_NONE;
  CreateRBaseElevatorChild((void*)p, 1, 0);
  gWorld.range.left = PIXEL(0);
  gWorld.range.top = PIXEL(0);
  gWorld.range.right = MAX_X;
  gWorld.range.bottom = MAX_Y;
  p->minLevel = 0;
  p->maxLevel = 5;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  RBaseElevator_Update(p);
}

// エレベーターの天井側の足場, 木と MMX の見た目のときは飾りとして表示もする
static void RBaseElevator_InitChild(RBaseElevator* p) {
  RBaseElevator* q = (RBaseElevator*)p->owner;
  p->work[2] = 0;
  if (q->skin != ELEVATOR_DEFAULT) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    if (q->skin == ELEVATOR_WOOD) {
      SetSpriteAnimation(p, MOTION(OM137_ELEVATOR_WOOD, 0));
    } else {
      SetSpriteAnimation(p, MOTION(OM138_ELEVATOR_MMX, 0));
      p->work[2] = PANIM_187;
      p->animPalID = GetEntityPaletteID(p);
      StartPaletteAnimation(p->work[2], (p->animPalID << 5) | 0x200);
    }
    SET_FACING(p, FALSE);
    p->renderPrio = 15;
  }
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sRBaseElevatorChildSize;
  p->physicsAttr = SHAPE_BLOCK;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  RBaseElevator_Update(p);
}

static void RBaseElevator_UpdateMain(RBaseElevator* p) {
  if (p->mode[1] != 0) {
    RBaseElevator_Move(p);
  } else {
    RBaseElevator_Wait(p);
  }
}

// 木と MMX の見た目の飾り, 親のエレベーターが動き出すか止まると見た目を切り替える
static void RBaseElevator_UpdateChild(RBaseElevator* p) {
  RBaseElevator* q = (RBaseElevator*)p->owner;
  if (q->skin != ELEVATOR_DEFAULT) {
    if (p->mode[1] != q->mode[1]) {
      if (q->mode[1] != 0) {
        if (q->skin == ELEVATOR_WOOD) {
          SetSpriteAnimation(p, MOTION(OM137_ELEVATOR_WOOD, 2));
        } else {
          RemovePaletteAnimation(p->work[2]);
          p->work[2] = PANIM_188;
          StartPaletteAnimation(PANIM_188, (p->animPalID << 5) | 0x200);
        }
      } else {
        if (q->skin == ELEVATOR_WOOD) {
          SetSpriteAnimation(p, MOTION(OM137_ELEVATOR_WOOD, 0));
        } else {
          RemovePaletteAnimation(p->work[2]);
          p->work[2] = PANIM_187;
          StartPaletteAnimation(PANIM_187, (p->animPalID << 5) | 0x200);
        }
      }
    }
    p->mode[1] = q->mode[1];
    UpdateSpriteAnimation(p);
  }
  StepPaletteAnimation(p->work[2]);
  p->pos = q->pos;
  if (q->mode[0] >= ENTITY_DIE) {
    if (p->work[2] != 0) {
      RemovePaletteAnimation(p->work[2]);
    }
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
  }
}

// 乗ったプレイヤーが立ち止まって上下を押すと, 隣の階へ動き出す
static void RBaseElevator_Wait(RBaseElevator* p) {
  if (p->mode[2] == 0) {
    if (p->skin == ELEVATOR_DEFAULT) {
      if (p->level <= 5) {
        SetSpriteAnimation(p, sRBaseElevatorMotions[p->level]);
      } else {
        SetSpriteAnimation(p, sRBaseElevatorMotions[0]);
      }
    } else if (p->skin == ELEVATOR_WOOD) {
      SetSpriteAnimation(p, MOTION(OM137_ELEVATOR_WOOD, 1));
    } else {
      SetSpriteAnimation(p, MOTION(OM138_ELEVATOR_MMX, 1));
    }
    UpdateSpriteAnimation(p);
    VELOCITY(p)->y = 0;
    gWorld.range.left = PIXEL(0);
    gWorld.range.top = PIXEL(0);
    gWorld.range.right = MAX_X;
    gWorld.range.bottom = MAX_Y;
    p->mode[2]++;
  }
  if (((p->body).status & BODY_STATUS_HIT) && ((*(u32*)pZero2->mode & 0xFFFF00) == GAMEMODE(0, ZERO_GROUND, GROUND_IDLE, 0))) {
    if ((p->level > p->minLevel) && (gStageRun.input & DPAD_UP)) {
      VELOCITY(p)->y = -PIXEL(2);
      p->mode[1] = 1, p->mode[2] = 0;
      RBaseElevator_Update(p);
      return;
    }
    if ((p->level < p->maxLevel) && (gStageRun.input & DPAD_DOWN)) {
      VELOCITY(p)->y = PIXEL(2);
      p->mode[1] = 1, p->mode[2] = 0;
      RBaseElevator_Update(p);
      return;
    }
  }
  if (p->se != MUS_NONE) {
    StopSound(p->se);
    p->se = MUS_NONE;
  }
}

// 1 階分動いたら止まる, 動いている間はステージの範囲をエレベーターの周りに絞る
static void RBaseElevator_Move(RBaseElevator* p) {
  if (p->mode[2] == 0) {
    if (p->se == MUS_NONE) {
      p->se = PlaySound(SE_ELEVATOR);
    }
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  if (VELOCITY(p)->y > 0) {
    if (p->pos.y >= (p->origin).y + (p->level + 1) * PIXEL(160)) {
      p->level++;
      p->mode[1] = 0, p->mode[2] = 0;
    }
  } else {
    if (p->pos.y <= (p->origin).y + (p->level - 1) * PIXEL(160)) {
      p->level--;
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
  gWorld.range.left = PIXEL(1592);
  gWorld.range.right = PIXEL(1640);
  gWorld.range.top = p->pos.y - PIXEL(64);
  gWorld.range.bottom = p->pos.y + PIXEL(4);
}

static const HitboxDef sRBaseElevatorHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 0xFF,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(8), PIXEL(16), PIXEL(18)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           damage : 0xFF,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};

static const MotionID sRBaseElevatorMotions[6] = {
    MOTION(OM115_ELEVATOR, 6),
    MOTION(OM115_ELEVATOR, 5),
    MOTION(OM115_ELEVATOR, 4),
    MOTION(OM115_ELEVATOR, 3),
    MOTION(OM115_ELEVATOR, 2),
    MOTION(OM115_ELEVATOR, 1),
};

static const Rect sRBaseElevatorSize = {PIXEL(0), PIXEL(8), PIXEL(64), PIXEL(16)};
static const Rect sRBaseElevatorChildSize = {PIXEL(0), -PIXEL(72), PIXEL(64), PIXEL(16)};

#undef level
