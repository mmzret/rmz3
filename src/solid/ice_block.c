#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "solid.h"
#include "sound.h"
#include "stage/spacecraft.h"
#include "stagerun.h"
#include "world.h"

// 壊れた宇宙船の屋内とかで上から落ちてくる氷ブロック

static const HitboxDef sIceBlockHitboxDefs[2];
static const Rect sIceBlock_Size;

static void IceBlock_Init(Solid* p);
static void IceBlock_Update(Solid* p);
static void IceBlock_Die(Solid* p);
static void IceBlock_Disappear(Solid* p);

const SolidRoutine gIceBlockRoutine = {
    [ENTITY_INIT] = IceBlock_Init,
    [ENTITY_UPDATE] = IceBlock_Update,
    [ENTITY_DIE] = IceBlock_Die,
    [ENTITY_DISAPPEAR] = IceBlock_Disappear,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void IceBlock_Init(Solid* p) {
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->pos.x += PIXEL(8);
  p->pos.y -= PIXEL(11);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);

  if (FUN_0800bd38(p->pos.x, p->pos.y) == 0) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(32);
    if (FUN_0800bd38(p->pos.x, p->pos.y) == 0) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (FUN_0800bd38(p->pos.x, p->pos.y + PIXEL(32))) {
      p->pos.y += PIXEL(32);
    }
    p->flags2 |= ENTI_PHYSICS;
    p->size = &sIceBlock_Size;
    p->physicsAttr = TATTR_CONVEYOR1 | TATTR_SLIP | TATTR_B11 | SHAPE_BLOCK;
    FUN_0800bd78(p->pos.x, p->pos.y);
    SetSpriteAnimation(p, MOTION(OM203_ICE_BLOCK, 1));
    INIT_BODY(p, &sIceBlockHitboxDefs[1], 80, NULL);
    p->mode[1] = p->work[0] = 2;
  } else {
    SetSpriteAnimation(p, MOTION(OM203_ICE_BLOCK, 0));
    INIT_BODY(p, &sIceBlockHitboxDefs[0], 80, NULL);
  }
  IceBlock_Update(p);
}

// 画面に近づいたら落ち始め, 着地したら2回当てると割れる足場になる
static void IceBlock_Update(Solid* p) {
  s32 y;

  switch (p->mode[1]) {
    case 0: {
      Camera* cam;
      UpdateSpriteAnimation(p);
      cam = CAM;
      if (!((p->pos.x <= cam->pos.x + PIXEL(120) - 1) && (p->pos.x >= cam->pos.x - PIXEL(120)) && (p->pos.y >= cam->pos.y - PIXEL(152)))) {
        break;
      }
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sIceBlock_Size;
      p->physicsAttr = TATTR_CONVEYOR1 | TATTR_SLIP | TATTR_B11 | SHAPE_BLOCK;
      FUN_0800bd78(p->pos.x, p->pos.y);
      p->work[0] = 1;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(1) / 4;
      }
      y = p->pos.y + VELOCITY(p)->y;
      p->pos.y = y;
      UNK_COORD(p)->y = y;
      if (Collision_PushOutUp(p->pos.x, y)) {
        if (VELOCITY(p)->y > PIXEL(2)) {
          PlaySound(SE_UNK_11d);
          AppendQuake(4, &p->pos);
        }
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        VELOCITY(p)->y = 0;
        Hitbox_SetDefs(&p->body, &sIceBlockHitboxDefs[1]);
        SetSpriteAnimation(p, MOTION(OM203_ICE_BLOCK, 1));
        p->work[0] = 2;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (!Collision_PushOutUp(p->pos.x, p->pos.y + 1)) {
        Hitbox_SetDefs(&p->body, &sIceBlockHitboxDefs[0]);
        p->work[0] = 1;
        p->mode[1] = 1;
      }
      if ((p->body).status & BODY_STATUS_WHITE) {
        if (MOTION_VALUE(p) == MOTION(OM203_ICE_BLOCK, 1)) {
          SetSpriteAnimation(p, MOTION(OM203_ICE_BLOCK, 2));
        } else {
          EXIT_BODY(p);
          p->flags2 &= ~ENTI_PHYSICS;
          SET_SOLID_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
  }
}

// 割れたら点滅しながら落ちていき, 画面から離れたら消える
static void IceBlock_Die(Solid* p) {
  s32 y;

  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM203_ICE_BLOCK, 3));
      PlaySound(SE_ICE_BREAK);
      VELOCITY(p)->y = 0;
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3]++ & 1) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags |= DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.125);
      }
      y = p->pos.y + VELOCITY(p)->y;
      p->pos.y = y;
      UNK_COORD(p)->y = y;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        SET_SOLID_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

static void IceBlock_Disappear(Solid* p) {
  if (p->work[0] == 1) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
  if (p->work[0] != 0) {
    FUN_0800bdd4(p->pos.x, p->pos.y - PIXEL(8));
  }
  DeleteSolid((void*)p);
}

static const HitboxDef sIceBlockHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 254,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(20), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(12), PIXEL(40), PIXEL(28)},
     },
};

static const Rect sIceBlock_Size = {PIXEL(0), -PIXEL(12), PIXEL(32), PIXEL(32)};  // 0x083710d8
