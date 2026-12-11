#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

static const HitboxDef sBeeServerHoneyHitboxDefs[4];

void BeeServerHoney_Init(Projectile* p);
void BeeServerHoney_Update(Projectile* p);
void BeeServerHoney_Die(Projectile* p);

const ProjectileRoutine gBeeServerHoneyRoutine = {
    [ENTITY_INIT] = (void*)BeeServerHoney_Init,
    [ENTITY_UPDATE] = (void*)BeeServerHoney_Update,
    [ENTITY_DIE] = (void*)BeeServerHoney_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateBeeServerHoneyGlobs(void) {
  s32 i;
  for (i = 0; i < 5; i++) {
    Projectile* p = AllocEntityFirst(gProjectileHeaderPtr);
    if (p != NULL) {
      INIT_PROJECTILE_ROUTINE(p, PROJ_18);
      p->work[0] = 2;
    }
  }
}

void CreateBeeServerHoneySplash(s32 x, s32 y) {
  Projectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_18);
    p->work[0] = 1;
    p->pos.x = x, p->pos.y = y;
  }
}

void CreateBeeServerHoney(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 2; i++) {
    Projectile* p = AllocEntityFirst(gProjectileHeaderPtr);
    if (p != NULL) {
      INIT_PROJECTILE_ROUTINE(p, PROJ_18);
      p->work[0] = 0;
      // IDIOM(plus-minus-n)
      p->pos.x = x - PIXEL(28) + (PIXEL(56) * i);
      p->pos.y = y + PIXEL(8);
      p->work[2] = i;
    }
  }
}

void BeeServerHoney_OnHit(HitboxBody* _, Coords32* c1, Coords32* c2) {}

static const u8 sBeeServerHoneyInitModes[4];

void BeeServerHoney_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sBeeServerHoneyInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sBeeServerHoneyHitboxDefs, 1, BeeServerHoney_OnHit);
  BeeServerHoney_Update(p);
}

void BeeServerHoney_PreUpdateNop0(Projectile* p);
void BeeServerHoney_PreUpdateNop3(Projectile* p);

static void BeeServerHoney_Fly(Projectile* p);
static void BeeServerHoney_Drip(Projectile* p);
static void BeeServerHoney_Puddle(Projectile* p);
static void BeeServerHoney_Splash(Projectile* p);
static void BeeServerHoney_Stick(Projectile* p);

void BeeServerHoney_Update(Projectile* p) {
  static const ProjectileFunc sBeeServerHoneyPreUpdates[5] = {
      BeeServerHoney_PreUpdateNop0,
      BeeServerHoney_PreUpdateNop0,
      BeeServerHoney_PreUpdateNop0,
      BeeServerHoney_PreUpdateNop3,
      BeeServerHoney_PreUpdateNop3,
  };
  static const ProjectileFunc sBeeServerHoneyModes[5] = {
      BeeServerHoney_Fly,
      BeeServerHoney_Drip,
      BeeServerHoney_Puddle,
      BeeServerHoney_Splash,
      BeeServerHoney_Stick,
  };
  (sBeeServerHoneyPreUpdates[p->mode[1]])(p);
  (sBeeServerHoneyModes[p->mode[1]])(p);
}

void BeeServerHoney_Die(Projectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

void BeeServerHoney_PreUpdateNop3(Projectile* p) {}

void BeeServerHoney_PreUpdateNop0(Projectile* p) {}

// 左右へ放物線を描いて飛び, 壁に当たったら垂れ始める
static void BeeServerHoney_Fly(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 speed;
      Hitbox_SetDefs(&p->body, &sBeeServerHoneyHitboxDefs[1]);
      SET_FACING(p, p->work[2]);
      speed = -PIXEL(2);
      VELOCITY(p)->x = p->work[2] * PIXEL(4) + speed;
      VELOCITY(p)->y = speed;
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->x < 0) {
        dx = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
        if (dx > 0) {
          p->pos.x += dx;
          p->mode[1] = 1;
          p->mode[2] = 0;
        }
      } else {
        dx = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
        if (dx < 0) {
          p->pos.x += dx;
          p->mode[1] = 1;
          p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->body).status & BODY_STATUS_HIT) {
    CreateBeeServerHoneyGlobs();
    CreateBeeServerHoneySplash(p->pos.x, p->pos.y);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 壁に付いた蜜が床まで垂れ落ちる, ゼロに当たったらくっつく
static void BeeServerHoney_Drip(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 x;
      Hitbox_SetDefs(&p->body, &sBeeServerHoneyHitboxDefs[2]);
      x = p->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = x - PIXEL(8);
      p->pos.x += (p->flags & X_FLIP) ? PIXEL(8) * 2 : 0;
      p->pos.y += PIXEL(8);
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->pos.y += PIXEL(0.5);
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        p->pos.y += dy;
        p->mode[1] = 2;
        p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->body).status & BODY_STATUS_HIT) {
    CreateBeeServerHoneyGlobs();
    CreateBeeServerHoneySplash(p->pos.x, p->pos.y);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 床に溜まった蜜, しばらくすると点滅しながら縮んで消える
static void BeeServerHoney_Puddle(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBeeServerHoneyHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      s32 dx;
      Hitbox_SetDefs(&p->body, &sBeeServerHoneyHitboxDefs[0]);
      p->work[2] = 255;
      p->work[3] = 0;
      EnableSpriteAnimation_Affine(p);
      GotoSpriteAnimation(p, MOTION(OM070_BEESERVER, 6), 3, 1);
      VELOCITY(p)->x = 32;
      dx = 32;
      if (p->flags & X_FLIP) {
        dx = -32;
      }
      VELOCITY(p)->x = dx;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[3]++;
      if (p->work[3] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      p->work[2] -= 4;
      (p->spr).mag.x = p->work[2];
      (p->spr).mag.y = p->work[2];
      if (p->work[2] < 8) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->body).status & BODY_STATUS_HIT) {
    CreateBeeServerHoneyGlobs();
    CreateBeeServerHoneySplash(p->pos.x, p->pos.y);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// ゼロに当たったときにゼロの頭の上で弾ける蜜
static void BeeServerHoney_Splash(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = pZero2->pos.x;
      p->pos.y = pZero2->pos.y - PIXEL(16);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ゼロの体のあちこちに付く蜜, 128 フレーム経つか連打で外れると点滅して消える
static void BeeServerHoney_Stick(Projectile* p) {
  if (pZero2->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      ZERO_B4(pZero2)->globbed++;
      VELOCITY(p)->x = 16;
      p->work[3] = 128;
      // IDIOM(plus-minus-n)
      UNK_COORD(p)->x = (RANDOM(gRng) & 0xFFF) - PIXEL(8);
      UNK_COORD(p)->y = -(RANDOM(gRng) % PIXEL(24));
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x -= Player_CountButtonMashing(pZero2);
      if ((--p->work[3] == 0) || (VELOCITY(p)->x < 0) || ((pZero2->body).status & BODY_STATUS_DEAD) || ((pZero2->body).hp == 0)) {
        p->mode[2]++;
      }
      p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
      p->pos.y = pZero2->pos.y + UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      ZERO_B4(pZero2)->globbed--;
      p->work[2] = 30;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
      p->pos.y = pZero2->pos.y + UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const HitboxDef sBeeServerHoneyHitboxDefs[4] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(5), -PIXEL(8), PIXEL(8), PIXEL(21)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), -PIXEL(3), PIXEL(8), PIXEL(9)},
     },
};

static const u8 sBeeServerHoneyInitModes[4] = {0, 3, 4, 0};
