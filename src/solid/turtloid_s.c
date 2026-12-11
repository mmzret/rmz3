#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "solid.h"
#include "world.h"

// タートロイドS

static const HitboxDef HitboxDef_ARRAY_08370ea8[4];
static const HitboxDef HitboxDef_ARRAY_08370f08[4];
static const HitboxDef HitboxDef_ARRAY_08370f68[2];
static const HitboxDef HitboxDef_ARRAY_08370f98[2];
static const HitboxDef HitboxDef_ARRAY_08370fc8[3];

static const Rect Rect_08371014;
static const u8 sSolid23InitMode[4];

static void Solid23_Init(Solid* p);
static void Solid23_Update(Solid* p);
static void Solid23_Die(Solid* p);

const SolidRoutine gTurtloidSRoutine = {
    [ENTITY_INIT] = (void*)Solid23_Init,
    [ENTITY_UPDATE] = (void*)Solid23_Update,
    [ENTITY_DIE] = (void*)Solid23_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Solid23_OnHit(HitboxBody* _, Coords32* r1, Coords32* r2) { return; }

static void Solid23_Init(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSolid23InitMode[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &HitboxDef_ARRAY_08370ea8[0], 1, Solid23_OnHit);
  p->pos.y = gWorld.sea;
  Solid23_Update(p);
}

static void nop_080d8330(Solid* _);
static void Solid23_Swim(Solid* p);
static void Solid23_Flinch(Solid* p);
static void Solid23_FlipOver(Solid* p);
static void Solid23_Platform(Solid* p);
static void Solid23_TurnUpright(Solid* p);

static void Solid23_Update(Solid* p) {
  static const SolidFunc sSolid23Updates1[5] = {
      nop_080d8330,
      nop_080d8330,
      nop_080d8330,
      nop_080d8330,
      nop_080d8330,
  };
  static const SolidFunc sSolid23Updates2[5] = {
      Solid23_Swim,
      Solid23_Flinch,
      Solid23_FlipOver,
      Solid23_Platform,
      Solid23_TurnUpright,
  };
  (sSolid23Updates1[p->mode[1]])(p);
  (sSolid23Updates2[p->mode[1]])(p);
}

static void Solid23_Die(Solid* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void nop_080d8330(Solid* _) {}

// 海面を泳ぎ, 攻撃を受けたらひるむ
static void Solid23_Swim(Solid* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370ea8);
      SetSpriteAnimation(p, MOTION(OM121_TURTLOID_S, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->body).status & BODY_STATUS_WHITE) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }

  dy = gWorld.sea - p->pos.y;
  if (dy < 0) dy += 7;
  p->pos.y += (dy >> 3);
}

// しばらくひるんでから正面を向く
static void Solid23_Flinch(Solid* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370f08);
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(OM121_TURTLOID_S, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }

    case 2: {
      Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370f68);
      SetSpriteAnimation(p, MOTION(OM121_TURTLOID_S, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }

  dy = gWorld.sea - p->pos.y;
  if (dy < 0) {
    dy += 7;
  }
  p->pos.y += (dy >> 3);
}

// 裏返って足場になる
static void Solid23_FlipOver(Solid* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_SEA_LEVEL);
      SetSpriteAnimation(p, MOTION(OM121_TURTLOID_S, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx > 3) {
        Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370f98);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }

  dy = gWorld.sea - p->pos.y;
  if (dy < 0) {
    dy += 7;
  }
  p->pos.y += (dy >> 3);
}

// 裏返ったまま足場になり, 乗られると少し沈む, しばらくすると起き上がりに移る
static void Solid23_Platform(Solid* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370fc8);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      const bool8 ok = pZero2->pos.y < (p->pos.y - PIXEL(13));

      if (ok) {
        p->flags2 |= ENTI_PHYSICS;
        p->size = (Rect*)&Rect_08371014;
        p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;
      } else {
        p->flags2 &= ~ENTI_PHYSICS;
      }

      if (((p->body).status & BODY_STATUS_HIT) && ok) {
        UNK_COORD(p)->y = PIXEL(4);
        p->work[2] = 0;
      } else {
        UNK_COORD(p)->y = 0;
        p->work[2]++;
        if (p->work[2] >= 192) {
          p->mode[1] = 4, p->mode[2] = 0;
        }
      }
      dy = gWorld.sea + UNK_COORD(p)->y - p->pos.y;
      if (dy < 0) {
        dy += 7;
      }
      p->pos.y += (dy >> 3);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 起き上がってプレイヤーの方を向き, 泳ぎに戻る
static void Solid23_TurnUpright(Solid* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 &= ~ENTI_PHYSICS;
      Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370f98);
      SetSpriteAnimation(p, MOTION(OM121_TURTLOID_S, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx > 1) {
        Hitbox_SetDefs(&p->body, HitboxDef_ARRAY_08370f68);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SET_FACING(p, p->pos.x < pZero2->pos.x);
      SetSpriteAnimation(p, MOTION(OM121_TURTLOID_S, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }

  dy = gWorld.sea - p->pos.y;
  if (dy < 0) {
    dy += 7;
  }
  p->pos.y += (dy >> 3);
}

static const HitboxDef HitboxDef_ARRAY_08370ea8[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(-17), PIXEL(36), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-3), PIXEL(57), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-40), PIXEL(-26), PIXEL(19), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x01,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(-40), PIXEL(-26), PIXEL(19), PIXEL(17)},
     },
};

static const HitboxDef HitboxDef_ARRAY_08370f08[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(-17), PIXEL(36), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-3), PIXEL(57), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-22), PIXEL(-31), PIXEL(19), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x01,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(-22), PIXEL(-31), PIXEL(19), PIXEL(17)},
     },
};

static const HitboxDef HitboxDef_ARRAY_08370f68[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(-17), PIXEL(36), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-3), PIXEL(57), PIXEL(17)},
     },
};

static const HitboxDef HitboxDef_ARRAY_08370f98[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(17), PIXEL(36), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(3), PIXEL(57), PIXEL(17)},
     },
};

static const HitboxDef HitboxDef_ARRAY_08370fc8[3] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(17), PIXEL(36), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(3), PIXEL(57), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-5), PIXEL(57), PIXEL(16)},
     },
};

static const u8 sSolid23InitMode[4] = {0, 0, 0, 0};

static const Rect Rect_08371014 = {PIXEL(0), -PIXEL(5), PIXEL(57), PIXEL(16)};
