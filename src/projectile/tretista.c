#include "projectile/tretista.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "vfx/battle.h"
#include "world.h"

static void TretistaProj_Init(TretistaProj* p);
static void TretistaProj_Update(TretistaProj* p);
static void TretistaProj_Die(TretistaProj* p);
typedef void (*TretistaProjFunc)(TretistaProj*);

static const TretistaProjFunc* const sTretistaProjModes[4];
static const HitboxDef sTretistaProjHitboxDefs[53];
static const Coords32 sTretistaContainerDebrisOffsets[10];

Solid* CreateSolid13(Entity*, Coords32*, Coords32*, u8);
Entity* CreateTretistaContainerDebris(Coords32*, u8, MotionID, u32);

// コンテナが壊れて破片を撒く
static inline void TretistaProj_ScatterContainer(TretistaProj* p) {
  s32 i;
  for (i = 0; i < 2; i++) {
    Coords32 c;
    c.x = p->pos.x + sTretistaContainerDebrisOffsets[i * 5 + 0].x, c.y = p->pos.y - PIXEL(30) + sTretistaContainerDebrisOffsets[i * 5 + 0].x;
    CreateTretistaContainerDebris(&c, (p->flags & X_FLIP) != 0, MOTION(CM173_TRETISTA_PROJECTILE, 1), RANDOM(gRng) & 3);
    c.x = p->pos.x + sTretistaContainerDebrisOffsets[i * 5 + 1].x, c.y = p->pos.y - PIXEL(30) + sTretistaContainerDebrisOffsets[i * 5 + 1].x;
    CreateTretistaContainerDebris(&c, (p->flags & X_FLIP) != 0, MOTION(CM173_TRETISTA_PROJECTILE, 2), RANDOM(gRng) & 3);
    c.x = p->pos.x + sTretistaContainerDebrisOffsets[i * 5 + 2].x, c.y = p->pos.y - PIXEL(30) + sTretistaContainerDebrisOffsets[i * 5 + 2].x;
    CreateTretistaContainerDebris(&c, (p->flags & X_FLIP) != 0, MOTION(CM173_TRETISTA_PROJECTILE, 3), RANDOM(gRng) & 3);
    c.x = p->pos.x + sTretistaContainerDebrisOffsets[i * 5 + 3].x, c.y = p->pos.y - PIXEL(30) + sTretistaContainerDebrisOffsets[i * 5 + 3].x;
    CreateTretistaContainerDebris(&c, (p->flags & X_FLIP) != 0, MOTION(CM173_TRETISTA_PROJECTILE, 4), RANDOM(gRng) & 3);
    c.x = p->pos.x + sTretistaContainerDebrisOffsets[i * 5 + 4].x, c.y = p->pos.y - PIXEL(30) + sTretistaContainerDebrisOffsets[i * 5 + 4].x;
    CreateTretistaContainerDebris(&c, (p->flags & X_FLIP) != 0, MOTION(CM173_TRETISTA_PROJECTILE, 5), RANDOM(gRng) & 3);
  }
}

const ProjectileRoutine gTretistaProjectileRoutine = {
    [ENTITY_INIT] = (void*)TretistaProj_Init,
    [ENTITY_UPDATE] = (void*)TretistaProj_Update,
    [ENTITY_DIE] = (void*)TretistaProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Projectile* CreateTretistaBreathGas(Entity* e, Coords32* c, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_19);
    p->work[0] = 0, p->work[1] = kind;
    (p->pos) = *c;
    p->owner = (void*)e;
  }
  return p;
}

Projectile* CreateTretistaPipe(Entity* e, Coords32* c, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_19);
    p->work[0] = 1, p->work[1] = kind;
    (p->pos) = *c;
    p->owner = (void*)e;
  }
  return p;
}

Projectile* CreateTretistaContainer(Entity* e, Coords32* c, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_19);
    p->work[0] = 2, p->work[1] = kind;
    (p->pos) = *c;
    p->owner = (void*)e;
  }
  return p;
}

Projectile* CreateTretistaLaserClaw(Entity* e, Coords32* c, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_19);
    p->work[0] = 3, p->work[1] = kind;
    (p->pos) = *c;
    p->owner = (void*)e;
  }
  return p;
}

static void TretistaProj_Init(TretistaProj* p) {
  if (p->work[0] == 0) {
    EnableSpriteAnimation_Normal(p);
    p->angle = 0;
    (p->spr).mag.x = 0x100;
    (p->spr).mag.y = 0x100;
    INIT_BODY(p, &sTretistaProjHitboxDefs[0], 1, NULL);
  } else if (p->work[0] == 1) {
    p->renderPrio = 25;
    EnableSpriteAnimation_Normal(p);
    INIT_BODY(p, &sTretistaProjHitboxDefs[1], 32, NULL);
  } else if (p->work[0] == 2) {
    EnableSpriteAnimation_Normal(p);
    p->link = NULL;
  } else if (p->work[0] == 3) {
    EnableSpriteAnimation_Normal(p);
    INIT_BODY(p, &sTretistaProjHitboxDefs[50], 1, NULL);
  }
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  p->signals = 0;
  p->work[2] = 255;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  p->mode[2] = 0;
  p->mode[3] = 0;
  TretistaProj_Update(p);
}

static void TretistaProj_Update(TretistaProj* p) { (sTretistaProjModes[p->work[0]][p->mode[1]])(p); }

static void TretistaProj_Die(TretistaProj* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// ガス弾, 弧を描いて落ちるか真横に転がり, 壁に当たると縮みながら点滅して消える
static void TretistaProj_BreathGas(TretistaProj* p) {
  if ((p->owner->mode[0] >= ENTITY_DIE) && (p->mode[2] < 12)) {
    p->mode[2] = 12;
  }
  if ((p->owner->mode[1] == 10) && (p->mode[2] < 12)) {
    p->mode[2] = 12;
  }
  if ((p->owner->mode[1] != 8) && (p->mode[2] < 12)) {
    p->mode[2] = 12;
  }
  switch (p->mode[2]) {
    case 0: {
      if (p->work[1] == 0) {
        p->work[2] = 40;
        VELOCITY(p)->x = -PIXEL(50) / p->work[2];
        VELOCITY(p)->y = -(PIXEL(112.5) / p->work[2]);
        p->work[2]--;
        p->mode[2]++;
      } else if (p->work[1] == 1) {
        p->work[2] = 40;
        VELOCITY(p)->x = PIXEL(50) / p->work[2];
        VELOCITY(p)->y = -(PIXEL(112.5) / p->work[2]);
        p->work[2]--;
        p->mode[2]++;
      } else if (p->work[1] == 2) {
        VELOCITY(p)->y = 0;
        VELOCITY(p)->x = -PIXEL(2);
        p->mode[2] = 10;
      } else if (p->work[1] == 3) {
        VELOCITY(p)->y = 0;
        VELOCITY(p)->x = PIXEL(2);
        p->mode[2] = 10;
      }
      SetSpriteAnimation(p, MOTION(CM174_TRETISTA_LASERCLAW, 0));
      UpdateSpriteAnimation(p);
      break;
    }
    case 1: {
      VELOCITY(p)->y += 36;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(12))) {
        if (VELOCITY(p)->x > 0) {
          VELOCITY(p)->x = PIXEL(2);
        } else {
          VELOCITY(p)->x = -PIXEL(2);
        }
        p->mode[2]++;
      } else {
        s32 push;
        if (VELOCITY(p)->x < 0) {
          push = Collision_PushOutRight(p->pos.x - PIXEL(12), p->pos.y - PIXEL(12));
        } else {
          push = Collision_PushOutLeft(p->pos.x + PIXEL(12), p->pos.y - PIXEL(12));
        }
        if (push != 0) {
          VELOCITY(p)->y = 0;
          p->mode[2] = 3;
        }
      }
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x < 0) {
        if (Collision_PushOutRight(p->pos.x - PIXEL(12), p->pos.y - PIXEL(12))) {
          p->mode[2]++;
        }
      } else if (Collision_PushOutLeft(p->pos.x + PIXEL(12), p->pos.y - PIXEL(12))) {
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      UNK_COORD(p)->x = 0x100;
      (p->spr).mag.x = UNK_COORD(p)->x;
      (p->spr).mag.y = UNK_COORD(p)->x;
      EXIT_BODY(p);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      s32 push;
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->x += Q8_MUL_FLOOR(-UNK_COORD(p)->x, Q8(0.125));
      VELOCITY(p)->y += 36;
      p->pos.y += VELOCITY(p)->y;
      push = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(12));
      if (push != 0) {
        p->pos.y += push;
      }
      (p->spr).mag.x = UNK_COORD(p)->x;
      (p->spr).mag.y = UNK_COORD(p)->x;
      if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 10: {
      VELOCITY(p)->y += 36;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(12))) {
        p->mode[2]++;
      }
      break;
    }
    case 11: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x < 0) {
        if (Collision_PushOutRight(p->pos.x - PIXEL(12), p->pos.y - PIXEL(12))) {
          p->mode[2]++;
        }
      } else if (Collision_PushOutLeft(p->pos.x + PIXEL(12), p->pos.y - PIXEL(12))) {
        p->mode[2]++;
      }
      break;
    }
    case 12: {
      UNK_COORD(p)->x = 0x100;
      (p->spr).mag.x = UNK_COORD(p)->x;
      (p->spr).mag.y = UNK_COORD(p)->x;
      EXIT_BODY(p);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->x += Q8_MUL_FLOOR(-UNK_COORD(p)->x, Q8(0.125));
      (p->spr).mag.x = UNK_COORD(p)->x;
      (p->spr).mag.y = UNK_COORD(p)->x;
      if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// パイプ, トレテスタが持ち上げて曲げてから投げ, 壁や床で跳ね返り, 最後は点滅して消える
static void TretistaProj_Pipe(TretistaProj* p) {
  Entity* q = p->owner;
  if (q->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if ((q->mode[1] == 10) && (p->mode[2] < 5)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (((p->body).status & BODY_STATUS_HIT) && !((p->body).prevStatus & BODY_STATUS_HIT)) {
    PlaySound(SE_HANU_REFLECT);
  }
  switch (p->mode[2]) {
    case 0: {
      p->pos = q->pos;
      if (q->flags & X_FLIP) {
        p->pos.x += PIXEL(42);
      } else {
        p->pos.x -= PIXEL(42);
      }
      p->pos.y -= PIXEL(104);
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 6));
      SET_FACING(p, (q->flags >> 4) & 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos = q->pos;
      if (q->flags & X_FLIP) {
        p->pos.x += PIXEL(42);
      } else {
        p->pos.x -= PIXEL(42);
      }
      p->pos.y -= PIXEL(104);
      UpdateSpriteAnimation(p);
      if (p->signals & TRETISTA_PROJ_LANDED) {
        p->signals &= ~TRETISTA_PROJ_LANDED;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos = q->pos;
      if (q->flags & X_FLIP) {
        p->pos.x += PIXEL(42);
      } else {
        p->pos.x -= PIXEL(42);
      }
      p->pos.y -= PIXEL(104);
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->signals & TRETISTA_PROJ_BEND_PIPE) {
        p->flags &= ~DISPLAY;
        p->signals &= ~TRETISTA_PROJ_BEND_PIPE;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->signals & TRETISTA_PROJ_THROW_PIPE) {
        p->signals &= ~TRETISTA_PROJ_THROW_PIPE;
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      p->pos = q->pos;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 7));
      p->renderPrio = 8;
      Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[2]);
      p->pos.y = q->pos.y - PIXEL(64);
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = -PIXEL(3.1875);
        p->pos.x -= PIXEL(86);
      } else {
        VELOCITY(p)->x = PIXEL(3.1875);
        p->pos.x += PIXEL(86);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      {
        s32 n = (p->motion).cmdIdx * 4;
        Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[n + 2]);
      }
      if ((p->body).status & BODY_STATUS_WHITE) {
        s32 vx = VELOCITY(p)->x;
        if (vx < 0) {
          if (p->pos.x > pZero2->pos.x) {
            VELOCITY(p)->x = Q8_MUL_FLOOR(-vx, PIXEL(1.5));
          } else {
            VELOCITY(p)->x = Q8_MUL_FLOOR(vx, PIXEL(1.5));
          }
        } else if (p->pos.x < pZero2->pos.x) {
          VELOCITY(p)->x = Q8_MUL_FLOOR(-vx, PIXEL(1.5));
        } else {
          VELOCITY(p)->x = Q8_MUL_FLOOR(vx, PIXEL(1.5));
        }
        p->mode[2] = 20;
      } else {
        s32 push;
        if (VELOCITY(p)->x < 0) {
          push = Collision_PushOutRight(p->pos.x - PIXEL(18), p->pos.y);
        } else {
          push = Collision_PushOutLeft(p->pos.x + PIXEL(18), p->pos.y);
        }
        if (push != 0) {
          p->pos.x += push;
          PlaySound(SE_HANU_REFLECT);
          p->mode[2]++;
        }
      }
      break;
    }
    case 7: {
      VELOCITY(p)->x = -Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
      VELOCITY(p)->y = -PIXEL(4);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      s32 push;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      {
        s32 n = (p->motion).cmdIdx * 4;
        Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[n + 2]);
      }
      if (VELOCITY(p)->x < 0) {
        push = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
      } else {
        push = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
      }
      if (push != 0) {
        p->pos.x += push;
      }
      {
        s32 dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(16));
        if (dy != 0) {
          PlaySound(SE_HANU_REFLECT);
          p->pos.x += dy;
          p->mode[2]++;
        }
      }
      break;
    }
    case 9: {
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
      VELOCITY(p)->y = -PIXEL(2.5);
      EXIT_BODY(p);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      s32 push;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (VELOCITY(p)->x < 0) {
        push = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
      } else {
        push = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
      }
      if (push != 0) {
        p->pos.x += push;
      }
      push = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(8));
      if (push != 0) {
        p->pos.y += push;
        p->mode[2]++;
      }
      break;
    }
    case 11: {
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
      VELOCITY(p)->y = -PIXEL(1);
      UNK_COORD(p)->y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->work[2] = 60;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.125));
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 8));
      Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[4]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      {
        s32 n = (p->motion).cmdIdx * 2;
        Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[n + 34]);
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        VELOCITY(p)->x = -Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.625));
        VELOCITY(p)->y = -PIXEL(2);
        PlaySound(SE_HANU_REFLECT);
        EXIT_BODY(p);
        p->mode[2]++;
      } else {
        s32 push;
        if (VELOCITY(p)->x < 0) {
          push = Collision_PushOutRight(p->pos.x - PIXEL(18), p->pos.y);
        } else {
          push = Collision_PushOutLeft(p->pos.x + PIXEL(18), p->pos.y);
        }
        if (push != 0) {
          PlaySound(SE_HANU_REFLECT);
          p->pos.x += push;
          VELOCITY(p)->x = -Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
          VELOCITY(p)->y = -PIXEL(4);
          p->mode[2]++;
        }
      }
      break;
    }
    case 22: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      s32 push;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      {
        s32 n = (p->motion).cmdIdx * 2;
        Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[n + 34]);
      }
      if (VELOCITY(p)->x < 0) {
        push = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
      } else {
        push = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
      }
      if (push != 0) {
        p->pos.x += push;
      }
      {
        s32 dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(16));
        if (dy != 0) {
          PlaySound(SE_HANU_REFLECT);
          p->pos.x += dy;
          p->mode[2]++;
        }
      }
      break;
    }
    case 24: {
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
      EXIT_BODY(p);
      p->work[2] = 0;
      VELOCITY(p)->y = -PIXEL(2.5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      s32 push;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (VELOCITY(p)->x < 0) {
        push = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
      } else {
        push = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
      }
      if (push != 0) {
        p->pos.x += push;
      }
      push = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(8));
      if (push != 0) {
        p->pos.y += push;
        p->mode[2]++;
      }
      break;
    }
    case 26: {
      EXIT_BODY(p);
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.75));
      VELOCITY(p)->y = -PIXEL(1);
      UNK_COORD(p)->y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->work[2] = 60;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 27: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.125));
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// コンテナ, トレテスタに持ち上げられて投げられ, 着地すると足場になり, 壊されると破片を撒いて消える
// 残差は破片を撒く 3 つのループで, 原典が 0x343FD / 0x269EC3 / 3 をループ外に出すところ, こちらは向きの & 1 の 1 を出して 0x269EC3 を毎回読む (+12 命令)
// 試済: 向きの式 (!= 0, >> 4 & 1, ?:, %2, u8 キャスト), 表の引き方 (ポインタ, [i * 5 + k], 2 次元), 未: 3 か所を inline でなく直に書く形
NON_MATCH void TretistaProj_Container(TretistaProj* p) {
#ifdef NONMATCHING_C
  Entity* q = p->owner;
  if (q->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (q->mode[1] == 10) {
    p->mode[2] = 8;
  }
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      p->pos = q->pos;
      p->pos.y += PIXEL(64);
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 0));
      SET_FACING(p, (q->flags >> 4) & 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos = q->pos;
      if (!(p->flags & X_FLIP)) {
        p->pos.x -= PIXEL(42);
      } else {
        p->pos.x += PIXEL(42);
      }
      p->pos.y -= PIXEL(100);
      UpdateSpriteAnimation(p);
      if (p->signals & TRETISTA_PROJ_LANDED) {
        p->signals &= ~TRETISTA_PROJ_LANDED;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos = q->pos;
      if (!(p->flags & X_FLIP)) {
        p->pos.x -= PIXEL(42);
      } else {
        p->pos.x += PIXEL(42);
      }
      p->pos.y -= PIXEL(100);
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos = q->pos;
      if (!(p->flags & X_FLIP)) {
        p->pos.x -= PIXEL(42);
      } else {
        p->pos.x += PIXEL(42);
      }
      p->pos.y -= PIXEL(100);
      UpdateSpriteAnimation(p);
      if (p->signals & TRETISTA_PROJ_THROW) {
        p->signals &= ~TRETISTA_PROJ_THROW;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      s32 x;
      p->pos = q->pos;
      SetSpriteAnimation(p, MOTION(CM173_TRETISTA_PROJECTILE, 0));
      p->pos.y = q->pos.y - PIXEL(64);
      if (!(p->flags & X_FLIP)) {
        x = p->pos.x - PIXEL(152);
        p->pos.x -= PIXEL(32);
      } else {
        x = p->pos.x + PIXEL(152);
        p->pos.x += PIXEL(32);
      }
      p->work[2] = 44;
      VELOCITY(p)->x = (x - p->pos.x) / p->work[2];
      {
        s32 vy = PIXEL(242);
        vy -= q->pos.y - p->pos.y;
        VELOCITY(p)->y = -(vy / p->work[2]);
      }
      p->work[2]--;
      p->link = (Entity*)CreateSolid13((Entity*)p, &p->pos, &p->pos, 0);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      s32 push;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      push = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (push != 0) {
        p->pos.y += push;
        if (p->link->mode[0] >= ENTITY_DIE) {
          p->link = NULL;
          PlaySound(SE_UNK_113);
          TretistaProj_ScatterContainer(p);
          p->flags &= ~DISPLAY;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        } else {
          EXIT_BODY(p);
          {
            Entity* solid = p->link;
            EXIT_BODY(solid);
          }
          p->link = NULL;
          p->mode[2]++;
        }
      } else {
        if (VELOCITY(p)->x < 0) {
          push = Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(32), p->pos.y - PIXEL(8));
        } else {
          push = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(32), p->pos.y - PIXEL(8));
        }
        if (push != 0) {
          p->pos.x += push;
          VELOCITY(p)->x = 0;
        }
        if (p->link->mode[0] >= ENTITY_DIE) {
          p->link = NULL;
          PlaySound(SE_UNK_113);
          TretistaProj_ScatterContainer(p);
          p->flags &= ~DISPLAY;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (p->signals & TRETISTA_PROJ_BREAK) {
        p->signals &= ~TRETISTA_PROJ_BREAK;
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      PlaySound(SE_UNK_113);
      if (p->link != NULL) {
        EXIT_BODY(p);
        {
          Entity* solid = p->link;
          EXIT_BODY(solid);
        }
      }
      TretistaProj_ScatterContainer(p);
      p->flags &= ~DISPLAY;
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
#else
  INCFUNC("asm/func/TretistaProj_Container.inc");
#endif
}

// レーザークロウ, 突進中はトレテスタの前に付いていき, 突進が終わると点滅して消える
static void TretistaProj_LaserClaw(TretistaProj* p) {
  Entity* q = p->owner;
  if ((q->mode[0] >= ENTITY_DIE) || (q->mode[1] == 10)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->pos = q->pos;
      Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[51]);
      SetSpriteAnimation(p, MOTION(CM174_TRETISTA_LASERCLAW, 1));
      SET_FACING(p, (q->flags >> 4) & 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos = q->pos;
      if (!(p->owner->flags & X_FLIP)) {
        p->pos.x -= PIXEL(64);
      } else {
        p->pos.x += PIXEL(64);
      }
      if (p->signals & TRETISTA_PROJ_DASH) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos = q->pos;
      SetSpriteAnimation(p, MOTION(CM174_TRETISTA_LASERCLAW, 2));
      Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[52]);
      SET_FACING(p, (q->flags >> 4) & 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos = q->pos;
      if (!(p->owner->flags & X_FLIP)) {
        p->pos.x -= PIXEL(64);
      } else {
        p->pos.x += PIXEL(64);
      }
      if (p->signals & TRETISTA_PROJ_DASH_END) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &sTretistaProjHitboxDefs[50]);
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->work[2] < 30) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] != 0) {
          break;
        }
      }
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

static void TretistaProj_BreathGas(TretistaProj* p);
static void TretistaProj_Pipe(TretistaProj* p);
void TretistaProj_Container(TretistaProj* p);
static void TretistaProj_LaserClaw(TretistaProj* p);

static const TretistaProjFunc sTretistaProjUpdates[4] = {
    TretistaProj_BreathGas,
    TretistaProj_Pipe,
    TretistaProj_Container,
    TretistaProj_LaserClaw,
};

static const TretistaProjFunc* const sTretistaProjModes[4] = {
    &sTretistaProjUpdates[0],
    &sTretistaProjUpdates[1],
    &sTretistaProjUpdates[2],
    &sTretistaProjUpdates[3],
};

static const HitboxDef sTretistaProjHitboxDefs[53] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), -PIXEL(11), PIXEL(50), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {PIXEL(8), -PIXEL(11), PIXEL(50), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(11), PIXEL(6), PIXEL(11), PIXEL(47)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(11), PIXEL(6), PIXEL(11), PIXEL(47)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), PIXEL(0), PIXEL(18), PIXEL(58)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {PIXEL(8), PIXEL(0), PIXEL(18), PIXEL(58)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(7), PIXEL(1), PIXEL(12), PIXEL(35)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(7), PIXEL(1), PIXEL(12), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(11), -PIXEL(9), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {-PIXEL(11), -PIXEL(9), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(9), PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(9), PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(9), PIXEL(28), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {PIXEL(0), PIXEL(9), PIXEL(28), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(9), PIXEL(60), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(9), PIXEL(60), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), -PIXEL(9), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {PIXEL(12), -PIXEL(9), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(9), PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(9), PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(8), PIXEL(0), PIXEL(18), PIXEL(58)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {-PIXEL(8), PIXEL(0), PIXEL(18), PIXEL(58)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(7), PIXEL(1), PIXEL(12), PIXEL(35)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(7), PIXEL(1), PIXEL(12), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(9), -PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {-PIXEL(9), -PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), PIXEL(8), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(12), PIXEL(8), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(9), PIXEL(28), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 2,
     range : {PIXEL(0), -PIXEL(9), PIXEL(28), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(9), PIXEL(60), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), PIXEL(9), PIXEL(60), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(9), PIXEL(28), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(9), PIXEL(60), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(9), -PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), PIXEL(8), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(8), PIXEL(0), PIXEL(18), PIXEL(58)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(7), PIXEL(1), PIXEL(12), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), -PIXEL(9), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(9), PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(9), PIXEL(28), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(9), PIXEL(60), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(11), -PIXEL(9), PIXEL(13), PIXEL(49)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(9), PIXEL(12), PIXEL(48), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), PIXEL(0), PIXEL(18), PIXEL(58)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(7), PIXEL(1), PIXEL(12), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), -PIXEL(11), PIXEL(50), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(11), PIXEL(6), PIXEL(11), PIXEL(47)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(29), -PIXEL(38), PIXEL(22), PIXEL(54)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(47), -PIXEL(34), PIXEL(90), PIXEL(26)},
     },
};  // 0x0836B4F4

// clang-format off
static const Coords32 sTretistaContainerDebrisOffsets[10] = {
    {PIXEL(28), PIXEL(24)},
    {-PIXEL(28), -PIXEL(24)},
    {PIXEL(14), PIXEL(10)},
    {-PIXEL(14), -PIXEL(10)},
    {PIXEL(28), -PIXEL(24)},
    {-PIXEL(28), PIXEL(24)},
    {-PIXEL(14), PIXEL(10)},
    {PIXEL(14), -PIXEL(10)},
    {PIXEL(0), PIXEL(0)},
    {PIXEL(0), PIXEL(0)},
};
// clang-format on
