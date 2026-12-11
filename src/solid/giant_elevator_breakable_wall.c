#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "progress.h"
#include "quake.h"
#include "random.h"
#include "solid.h"
#include "sound.h"
#include "stage/giant_elevator.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"

// 巨大エレベーターの壊せる壁

static const HitboxDef sGiantElevatorBreakableWallHitboxDef;

static void GiantElevatorBreakableWall_Init(Solid* p);
static void GiantElevatorBreakableWall_Update(Solid* p);
static void GiantElevatorBreakableWall_Die(Solid* p);

const SolidRoutine gGiantElevatorBreakableWallRoutine = {
    [ENTITY_INIT] = (void*)GiantElevatorBreakableWall_Init,
    [ENTITY_UPDATE] = (void*)GiantElevatorBreakableWall_Update,
    [ENTITY_DIE] = (void*)GiantElevatorBreakableWall_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void GiantElevatorBreakableWall_Init(Solid* p) {
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  if (p->work[0] == 0) {
    if (FLAG(gRunProgress.progress.flags, FLAG_GIANT_ELEVATOR_WALL_BROKEN)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    } else {
      INIT_BODY(p, &sGiantElevatorBreakableWallHitboxDef, 0, NULL);
      SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
      GiantElevatorBreakableWall_Update(p);
    }
    return;
  }

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM156_GIANT_ELEVATOR_BREAKABLE_WALL, 0));
  SET_SOLID_ROUTINE(p, ENTITY_DIE);
  GiantElevatorBreakableWall_Die(p);
}

// リコイルロッドで押されると壁のタイルを消して崩れ, 破片を3つ落とす
static void GiantElevatorBreakableWall_Update(Solid* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      s16 i;
      EXIT_BODY(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM156_GIANT_ELEVATOR_BREAKABLE_WALL, 0));
      GiantElevator_RemoveBreakableWall();
      AppendQuake(4, &p->pos);
      PlaySound(SE_UNK_11d);
      for (i = 0; i < 3; i++) {
        Solid* q = AllocEntityLast(gSolidHeaderPtr);
        if (q != NULL) {
          s32 y;
          INIT_SOLID_ROUTINE(q, SOLID_GIANT_ELEVATOR_BREAKABLE_WALL);
          q->work[0] = 1;
          q->pos.x = p->pos.x;
          y = p->pos.y;
          if (i == 0) {
            y -= PIXEL(16);
          }
          q->pos.y = y;
          if (i > 1) {
            q->pos.y = y + PIXEL(16) * i;
          }
        }
      }
      SET_SOLID_ROUTINE(p, ENTITY_DIE);
      GiantElevatorBreakableWall_Die(p);
    }
  }
}

// 砂煙を出して落ちていき, 画面から離れたら消える
static void GiantElevatorBreakableWall_Die(Solid* p) {
  s32 y;
  if (p->mode[1] == 0) {
    Coords32 c;
    c.x = p->pos.x + (RANDOM(gRng) & 0x7FF);
    // IDIOM(plus-minus-n)
    c.y = p->pos.y + (RANDOM(gRng) & 0xFFF) - PIXEL(8);
    CreateBattleVFX(BATTLE_VFX_PUFF, &c);
    p->mode[1]++;
  }
  UpdateSpriteAnimation(p);
  if (VELOCITY(p)->y < PIXEL(7)) {
    VELOCITY(p)->y += PIXEL(0.125);
  }
  y = p->pos.y + VELOCITY(p)->y;
  p->pos.y = y;
  UNK_COORD(p)->y = y;
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
    p->flags &= ~DISPLAY;
    SET_SOLID_ROUTINE(p, ENTITY_EXIT);
  }
}

static const HitboxDef sGiantElevatorBreakableWallHitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  damage : 0,
  // リコイルロッドの攻撃 (属性はどれでも) にだけ反応する, リコイルロッドで押せる
  attr : {hurtMask : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_THUNDER) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_FLAME) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_ICE)},
  hitzone : 0xFF,
  remaining : 0,
  range : {PIXEL(0), PIXEL(8), PIXEL(16), PIXEL(64)},
};
