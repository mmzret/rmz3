#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "quake.h"
#include "random.h"
#include "solid.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

static const HitboxDef sAnatreCubeHitboxDefs[];
static const Rect sAnatreCubeSize;

static void AnatreCube_Init(Solid* p);
static void AnatreCube_Update(Solid* p);
static void AnatreCube_Die(Solid* p);

const SolidRoutine gAnatreCubeRoutine = {
    [ENTITY_INIT] = AnatreCube_Init,
    [ENTITY_UPDATE] = AnatreCube_Update,
    [ENTITY_DIE] = AnatreCube_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

Solid* CreateAnatreCubeKind0(Coords32* c) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_ANATRE_CUBE);
    p->work[0] = 0;
    UNK_COORD(p)->y = p->pos.x = c->x;
    p->pos.y = c->y;
  }
  return p;
}

Solid* CreateAnatreCubeKind1(u8 r0, Coords32* c) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_ANATRE_CUBE);
    p->work[0] = 1;
    p->work[1] = r0;
    p->pos.x = c->x;
    p->pos.y = c->y;
  }
  return p;
}

static void AnatreCube_InitKind0(Solid* p);
static void AnatreCube_InitKind1(Solid* p);

static void AnatreCube_Init(Solid* p) {
  static const SolidFunc sAnatreCubeInits[2] = {
      AnatreCube_InitKind0,
      AnatreCube_InitKind1,
  };
  (sAnatreCubeInits[p->work[0]])(p);
}

static void AnatreCube_UpdateKind0(Solid* p);
static void AnatreCube_UpdateKind1(Solid* p);

static void AnatreCube_Update(Solid* p) {
  static const SolidFunc sAnatreCubeUpdates[2] = {
      AnatreCube_UpdateKind0,
      AnatreCube_UpdateKind1,
  };
  (sAnatreCubeUpdates[p->work[0]])(p);
}

static void AnatreCube_Die(Solid* p) {
  // nop
  return;
}

static void AnatreCube_InitKind0(Solid* p) {
  p->flags |= FLIPABLE;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - (PIXEL(32) - 1);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
}

// リコイルロッドで押されると押された向きへ 2 マス滑り, 下に床が無ければ落ちる
static void AnatreCube_UpdateKind0(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(44)) {
        break;
      }
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM112_ANATRE_CUBE, 0));
      p->renderPrio = 29;
      INIT_BODY(p, &sAnatreCubeHitboxDefs[0], 0, NULL);
      p->flags2 &= ~WHITE_PAINTABLE;
      p->invincibleID = p->uniqueID;
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sAnatreCubeSize;
      p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_RECOILED) {
        if (pZero2->pos.x > p->pos.x + PIXEL(16)) {
          VELOCITY(p)->x = p->pos.x - PIXEL(32);
          UNK_COORD(p)->x = -(PIXEL(16) - 1);
          p->work[2] = 0;
          p->mode[1] = 2;
          break;
        }
        if (pZero2->pos.x < p->pos.x - PIXEL(16)) {
          VELOCITY(p)->x = p->pos.x + PIXEL(32);
          UNK_COORD(p)->x = PIXEL(16) - 1;
          p->work[2] = 0;
          p->mode[1] = 2;
          break;
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(44)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        p->mode[1] = 0;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (UNK_COORD(p)->x < 0) {
        p->pos.x = (p->pos.x * 7 + VELOCITY(p)->x) / 8;
      } else {
        p->pos.x = (p->pos.x * 7 + VELOCITY(p)->x + 7) / 8;
      }
      if (Collision_PushOutUp(p->pos.x + UNK_COORD(p)->x, p->pos.y + PIXEL(31)) != 0) {
        if (UNK_COORD(p)->x < 0) {
          p->pos.x = VELOCITY(p)->x = (p->pos.x + PIXEL(8)) & 0x7FFFF000;
        } else {
          p->pos.x = VELOCITY(p)->x = p->pos.x & 0x7FFFF000;
        }
      }
      p->work[2]++;
      if (RANDOM(gRng) % ((p->work[2] >> 3) + 1) == 0) {
        Coords32 c;
        // IDIOM(plus-minus-n)
        c.x = p->pos.x + PIXEL((RANDOM(gRng) & 31) - 16);
        c.y = p->pos.y + PIXEL(36);
        if (Collision_PushOutUp(c.x, c.y) != 0) {
          CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        }
      }
      if (VELOCITY(p)->x == p->pos.x) {
        if ((Collision_PushOutUp(VELOCITY(p)->x + (PIXEL(16) - 1), p->pos.y + PIXEL(33)) == 0) && (Collision_PushOutUp(p->pos.x - (PIXEL(16) - 1), p->pos.y + PIXEL(33)) == 0)) {
          VELOCITY(p)->y = 0;
          p->mode[1] = 3;
        } else {
          VELOCITY(p)->x = 0;
          p->mode[1] = 1;
        }
      }
      break;
    }
    case 3: {
      s32 floor;
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(1) / 4;
      }
      p->pos.y += VELOCITY(p)->y;
      floor = 0;
      if (Collision_PushOutUp(p->pos.x + (PIXEL(16) - 1), p->pos.y + PIXEL(33)) != 0) {
        floor = Collision_FindFloorY(p->pos.x + (PIXEL(16) - 1), p->pos.y);
      }
      if (Collision_PushOutUp(p->pos.x - (PIXEL(16) - 1), p->pos.y + PIXEL(33)) != 0) {
        floor = Collision_FindFloorY(p->pos.x - (PIXEL(16) - 1), p->pos.y);
      }
      if (floor != 0) {
        PlaySound(SE_UNK_41);
        AppendQuake(2, &p->pos);
        p->pos.y = floor - (PIXEL(32) - 1);
        VELOCITY(p)->y = 0;
        VELOCITY(p)->x = 0;
        p->mode[1] = 1;
      }
      break;
    }
  }
}

// 床に置く, work[1] が 4 のときだけ右の壁に寄せる
static void AnatreCube_InitKind1(Solid* p) {
  p->flags |= FLIPABLE;
  if (p->work[1] != 4) {
    UNK_COORD(p)->x = MOTION(OM112_ANATRE_CUBE, 2);
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  } else {
    UNK_COORD(p)->x = MOTION(OM112_ANATRE_CUBE, 6);
    p->pos.x = Collision_FindRightWallX(p->pos.x, p->pos.y);
  }
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
}

// キューブで押すスイッチ, 何かが乗っている間は押された状態になり, 画面外に出たら消える
static void AnatreCube_UpdateKind1(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        return;
      }
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, UNK_COORD(p)->x + ANATRE_SWITCH_PRESSED(p->work[1]) * 2);
      INIT_BODY(p, &sAnatreCubeHitboxDefs[1], 0, NULL);
      p->flags2 &= ~WHITE_PAINTABLE;
      p->invincibleID = p->uniqueID;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (((p->body).status & BODY_STATUS_HIT) || (Collision_PushOutUp(p->pos.x - PIXEL(4), p->pos.y) != 0) || ((p->work[1] != 4) && (Collision_PushOutUp(p->pos.x + PIXEL(4), p->pos.y) != 0))) {
        ANATRE_SWITCH_PRESSED(p->work[1]) = TRUE;
      } else {
        ANATRE_SWITCH_PRESSED(p->work[1]) = FALSE;
      }
      if (ANATRE_SWITCH_PRESSED(p->work[1])) {
        if ((MOTION_VALUE(p) != UNK_COORD(p)->x + 1) && (MOTION_VALUE(p) != UNK_COORD(p)->x + 2)) {
          SetSpriteAnimation(p, UNK_COORD(p)->x + 1);
        }
      } else {
        if ((MOTION_VALUE(p) != UNK_COORD(p)->x) && (MOTION_VALUE(p) != UNK_COORD(p)->x + 3)) {
          SetSpriteAnimation(p, UNK_COORD(p)->x + 3);
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->mode[1] = 0;
      }
      break;
    }
  }
}

static const HitboxDef sAnatreCubeHitboxDefs[2] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 0,
     // リコイルロッドの攻撃 (属性はどれでも) にだけ反応する, リコイルロッドで押せる
      attr : {hurtMask : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_THUNDER) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_FLAME) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_ICE)},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(16), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(4)},
     },
};

static const Rect sAnatreCubeSize = {PIXEL(0), PIXEL(16), PIXEL(32), PIXEL(32)};
