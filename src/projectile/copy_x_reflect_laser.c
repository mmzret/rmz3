#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "trig.h"

// コピーエックス の 反射する光弾 (壁や床で跳ね返り, 3回を超えると弾ける)
typedef struct CopyXReflectLaser {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[12];      // 0xB4
  u8 moveAngle;       // 0xC0, 進む向き
  u8 unk_c1[3];       // 0xC1
} CopyXReflectLaser;
static_assert(sizeof(CopyXReflectLaser) == sizeof(Projectile));

static void CopyXReflectLaser_Init(CopyXReflectLaser* p);
static void CopyXReflectLaser_Update(CopyXReflectLaser* p);
static void CopyXReflectLaser_Die(CopyXReflectLaser* p);
static const HitboxDef sCopyXReflectLaserHitboxDefs[2];
void CreateCopyXLaserPtcl(Entity*, u8, u8);

const ProjectileRoutine gCopyXReflectLaserRoutine = {
    [ENTITY_INIT] = (void*)CopyXReflectLaser_Init,
    [ENTITY_UPDATE] = (void*)CopyXReflectLaser_Update,
    [ENTITY_DIE] = (void*)CopyXReflectLaser_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCopyXReflectLaser(Entity* q, u8 kind1, u8 kind2) {
  CopyXReflectLaser* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_29);
    p->owner = q;
    p->work[0] = kind1, p->work[1] = kind2;
  }
}

// コピーエックスの前から, work[0] が 0 なら真横へ, それ以外は斜め下へ撃ち出す
static void CopyXReflectLaser_Init(CopyXReflectLaser* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM096_COPYX_REFLECT_LASER, 0));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  INIT_BODY(p, &sCopyXReflectLaserHitboxDefs[0], 64, NULL);
  p->spr.oam.priority = 1;
  if (p->work[0] == 0) {
    if (p->flags & X_FLIP) {
      p->pos.x = q->pos.x + PIXEL(21);
      VELOCITY(p)->x = PIXEL(5);
    } else {
      p->pos.x = q->pos.x - PIXEL(21);
      VELOCITY(p)->x = -PIXEL(5);
    }
    p->pos.y = q->pos.y - PIXEL(23);
    VELOCITY(p)->y = 0;
  } else {
    if (p->flags & X_FLIP) {
      p->pos.x = q->pos.x + PIXEL(17);
      p->moveAngle = 0x20;
    } else {
      p->pos.x = q->pos.x - PIXEL(17);
      p->moveAngle = 0x60;
    }
    p->pos.y = q->pos.y - PIXEL(14);
    VELOCITY(p)->x = COS(p->moveAngle) * 5;
    VELOCITY(p)->y = SIN(p->moveAngle) * 5;
  }
  p->work[2] = 20;
  p->work[3] = 0;
  CopyXReflectLaser_Update(p);
}

// コピーエックスの構えが終わると飛び出し, 壁や床で跳ね返って 3 回目で弾ける
static void CopyXReflectLaser_Update(CopyXReflectLaser* p) {
  Entity* q = p->owner;
  UpdateSpriteAnimation(p);
  if ((p->mode[1] != 0) && (++p->work[2] > 2)) {
    CreateCopyXLaserPtcl((Entity*)p, 0, 0);
    p->work[2] = 0;
  }
  switch (p->mode[1]) {
    case 0: {
      if (--p->work[2] == 0xFF) {
        PlaySound(SE_COPYX_EX);
        p->mode[1] += 1 + p->work[0];
      } else if (p->work[0] == 0) {
        if (MOTION_VALUE(q) != MOTION(CM179_COPY_X, 27)) {
          PlaySound(SE_COPYX_EX);
          p->mode[1]++;
        }
      } else {
        if (MOTION_VALUE(q) != MOTION(CM179_COPY_X, 28)) {
          PlaySound(SE_COPYX_EX);
          p->mode[1] += 2;
        }
      }
      break;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        p->pos.x -= VELOCITY(p)->x;
        if (VELOCITY(p)->x < 0) {
          p->moveAngle = 0x20;
        } else {
          p->moveAngle = 0x60;
        }
        VELOCITY(p)->x = COS(p->moveAngle) * 5;
        VELOCITY(p)->y = SIN(p->moveAngle) * 5;
        p->work[3]++;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        p->pos.x -= VELOCITY(p)->x;
        VELOCITY(p)->x = -VELOCITY(p)->x;
      } else {
        p->pos.y += VELOCITY(p)->y;
        if (!Collision_GetAttrAt(p->pos.x, p->pos.y)) {
          break;
        }
        p->pos.y -= VELOCITY(p)->y;
        VELOCITY(p)->y = -VELOCITY(p)->y;
      }
      p->work[3]++;
      break;
    }
  }
  if (p->work[3] > 2) {
    CreateCopyXLaserPtcl((Entity*)p, 1, 0);
    CreateCopyXLaserPtcl((Entity*)p, 1, 0x20);
    CreateCopyXLaserPtcl((Entity*)p, 1, 0x40);
    CreateCopyXLaserPtcl((Entity*)p, 1, 0x60);
    CreateCopyXLaserPtcl((Entity*)p, 1, 0x80);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    CopyXReflectLaser_Die(p);
  }
}

static void CopyXReflectLaser_Die(CopyXReflectLaser* p) {
  p->flags &= ~DISPLAY;
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sCopyXReflectLaserHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
};  // 0x0836C2A0
