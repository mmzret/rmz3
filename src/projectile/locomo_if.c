#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "sound.h"
#include "vfx.h"
#include "vfx/battle.h"

static const HitboxDef sLocomoIFProjHitboxDefs[4];
static const u8 sLocomoIFProjInitModes[2];
static const MotionID sLocomoIFProjIceMotions[4];

// LocomoIF
static void LocomoIFProj_Init(Projectile* p);
static void LocomoIFProj_Update(Projectile* p);
static void LocomoIFProj_Die(Projectile* p);

const ProjectileRoutine gLocomoIFProjectileRoutine = {
    [ENTITY_INIT] = (void*)LocomoIFProj_Init,
    [ENTITY_UPDATE] = (void*)LocomoIFProj_Update,
    [ENTITY_DIE] = (void*)LocomoIFProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateLocomoIFChill(s32 x, s32 y, bool8 xflip) {
  Projectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_23);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = xflip;
  }
}

void CreateLocomoIFFlame(s32 x, s32 y, bool8 xflip) {
  Projectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_23);
    p->work[0] = 1;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = xflip;
  }
}

static void LocomoIFProj_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static void LocomoIFProj_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLocomoIFProjInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sLocomoIFProjHitboxDefs, 1, LocomoIFProj_OnHit);
  LocomoIFProj_Update(p);
}

static void LocomoIFProj_PreUpdateChill(Projectile* p);
static void LocomoIFProj_PreUpdateFlame(Projectile* p);
static void LocomoIFProj_PreUpdateIce(Projectile* p);

static void LocomoIFProj_UpdateChill(Projectile* p);
static void LocomoIFProj_UpdateFlame(Projectile* p);
static void LocomoIFProj_UpdateIce(Projectile* p);

static void LocomoIFProj_Update(Projectile* p) {
  static const ProjectileFunc sLocomoIFProjPreUpdates[3] = {
      LocomoIFProj_PreUpdateChill,
      LocomoIFProj_PreUpdateFlame,
      LocomoIFProj_PreUpdateIce,
  };
  static const ProjectileFunc sLocomoIFProjUpdates[3] = {
      LocomoIFProj_UpdateChill,
      LocomoIFProj_UpdateFlame,
      LocomoIFProj_UpdateIce,
  };
  (sLocomoIFProjPreUpdates[p->mode[1]])(p);
  (sLocomoIFProjUpdates[p->mode[1]])(p);
}

static void LocomoIFProj_Die(Projectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void LocomoIFProj_PreUpdateFlame(Projectile* p) {}

static void LocomoIFProj_PreUpdateChill(Projectile* p) {
  if ((p->body).status & BODY_STATUS_BINDING) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// ゼロを捕まえていなくなったか, ゼロが無敵になったら氷が砕けて消える
static void LocomoIFProj_PreUpdateIce(Projectile* p) {
  if (!((p->body).status & BODY_STATUS_BINDING) || ((pZero2->body).status & BODY_STATUS_WHITE)) {
    Coords32 c;
    c.x = p->pos.x, c.y = p->pos.y - PIXEL(16);
    FUN_080b7ffc((Entity*)p, &c, (MotionID*)sLocomoIFProjIceMotions, 4);
    PlaySound(SE_ICE_BREAK);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 冷気, 斜め上へ流れ, ゼロが無敵の間は捕まえない当たり判定に替える
static void LocomoIFProj_UpdateChill(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sLocomoIFProjHitboxDefs[0]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(2.5) - PIXEL(1.25);
      VELOCITY(p)->y = -PIXEL(0.5);
      SetSpriteAnimation(p, MOTION(OM087_LOCOMO_IF_CHILL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((pZero2->body).invincibleTime) {
        Hitbox_SetDefs(&p->body, &sLocomoIFProjHitboxDefs[3]);
      } else {
        Hitbox_SetDefs(&p->body, &sLocomoIFProjHitboxDefs[0]);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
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

// 炎, 弧を描いて飛び, 64 フレームで当たり判定を消して燃え尽きる
static void LocomoIFProj_UpdateFlame(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sLocomoIFProjHitboxDefs[1]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(2.25) - PIXEL(1.125);
      VELOCITY(p)->y = PIXEL(0.875);
      p->work[2] = 64;
      SetSpriteAnimation(p, MOTION(OM086_LOCOMO_IF_FLAME, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y -= 2;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y -= 2;
      EXIT_BODY(p);
      SetSpriteAnimation(p, MOTION(OM086_LOCOMO_IF_FLAME, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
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

// ゼロを閉じ込める氷, ゼロに重なって点滅しながら動けなくする
static void LocomoIFProj_UpdateIce(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ICE_40);
      p->work[2] = 0;
      Hitbox_SetDefs(&p->body, &sLocomoIFProjHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM088_LOCOMO_IF_ICE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      ZERO_B4(pZero2)->struggleRequest = 1;
      ZERO_B4(pZero2)->struggleMotion = 0;
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x = pZero2->pos.x;
      p->pos.y = pZero2->pos.y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sLocomoIFProjHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(2), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(17), PIXEL(21)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(64), PIXEL(64)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(2), PIXEL(16), PIXEL(16)},
     },
};

static const u8 sLocomoIFProjInitModes[2] = {0, 1};

static const MotionID sLocomoIFProjIceMotions[4] = {
    MOTION(OM088_LOCOMO_IF_ICE, 1),
    MOTION(OM088_LOCOMO_IF_ICE, 2),
    MOTION(OM088_LOCOMO_IF_ICE, 3),
    MOTION(OM088_LOCOMO_IF_ICE, 4),
};
