#include "projectile/blazin.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "vfx/battle.h"
#include "world.h"

typedef void (*BlazinProjectileFunc)(BlazinProjectile*);

static const HitboxDef sBlazinProjHitboxDefs[14];

static void BlazinProj_Init(BlazinProjectile* p);
static void BlazinProj_Update(BlazinProjectile* p);
static void BlazinProj_Die(BlazinProjectile* p);

const ProjectileRoutine gBlazinProjectileRoutine = {
    [ENTITY_INIT] = (void*)BlazinProj_Init,
    [ENTITY_UPDATE] = (void*)BlazinProj_Update,
    [ENTITY_DIE] = (void*)BlazinProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

BlazinProjectile* Unused_CreateBlazinBounceBall(Entity* q, Coords32* c) {
  BlazinProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_9);
    p->work[0] = 0;
    p->pos = *c;
    p->owner = q;
  }
  return p;
}

BlazinProjectile* CreateBlazinChainBurnerFlame(Entity* e, Coords32* c, Coords32* d) {
  BlazinProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_9);
    p->work[0] = 1;
    (*VELOCITY(p)) = *d;
    p->pos = *c;
    p->owner = e;
  }
  return p;
}

BlazinProjectile* CreateBlazinTailFlameBall(Entity* e, Coords32* c, Coords32* c2) {
  BlazinProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_9);
    p->work[0] = 2;
    p->pos = *c;
    (*UNK_COORD(p)) = *c2;
    p->owner = e;
  }
  return p;
}

BlazinProjectile* CreateBlazinEXFireBall(Entity* e, Coords32* c, Coords32* d, u8 angle) {
  BlazinProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_9);
    p->work[0] = 3;
    p->angle_b4 = angle;
    p->pos = *c;
    (*VELOCITY(p)) = *d;
    p->owner = e;
  }
  return p;
}

BlazinProjectile* CreateBlazinFrillBoomerang(Entity* e, Coords32* c, Coords32* d) {
  BlazinProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_9);
    p->work[0] = 4;
    (*VELOCITY(p)) = *d;
    p->pos = *c;
    p->owner = e;
  }
  return p;
}

static void BlazinProj_Init(BlazinProjectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    INIT_BODY(p, &sBlazinProjHitboxDefs[0], 16, NULL);
  } else if (p->work[0] == 1) {
    INIT_BODY(p, &sBlazinProjHitboxDefs[6], 1, NULL);
  } else if (p->work[0] == 2) {
    INIT_BODY(p, &sBlazinProjHitboxDefs[4], 1, NULL);
  } else if (p->work[0] == 3) {
    INIT_BODY(p, &sBlazinProjHitboxDefs[3], 1, NULL);
  } else if (p->work[0] == 4) {
    INIT_BODY(p, &sBlazinProjHitboxDefs[12], 1, NULL);
  }
  p->work[2] = 255;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  BlazinProj_Update(p);
}

static void BlazinProj_BounceBallMode0(BlazinProjectile* p);
static void BlazinProj_BounceBallMode1(BlazinProjectile* p);
static void BlazinProj_ChainBurnerFlameMode0(BlazinProjectile* p);
static void BlazinProj_ChainBurnerFlameMode1(BlazinProjectile* p);
static void BlazinProj_TailFlameBallMode0(BlazinProjectile* p);
static void BlazinProj_TailFlameBallMode1(BlazinProjectile* p);
static void BlazinProj_EXFireBallMode0(BlazinProjectile* p);
static void BlazinProj_EXFireBallMode1(BlazinProjectile* p);
static void BlazinProj_FrillBoomerangMode0(BlazinProjectile* p);
void BlazinProj_FrillBoomerangMode1(BlazinProjectile* p);

static const BlazinProjectileFunc sBlazinProjModes[5][2] = {
    {BlazinProj_BounceBallMode0,       BlazinProj_BounceBallMode1      },
    {BlazinProj_ChainBurnerFlameMode0, BlazinProj_ChainBurnerFlameMode1},
    {BlazinProj_TailFlameBallMode0,    BlazinProj_TailFlameBallMode1   },
    {BlazinProj_EXFireBallMode0,       BlazinProj_EXFireBallMode1      },
    {BlazinProj_FrillBoomerangMode0,   BlazinProj_FrillBoomerangMode1  },
};

static void BlazinProj_Update(BlazinProjectile* p) {
  static const BlazinProjectileFunc* const sBlazinProjUpdates[5] = {
      sBlazinProjModes[0],
      sBlazinProjModes[1],
      sBlazinProjModes[2],
      sBlazinProjModes[3],
      sBlazinProjModes[4],
  };
  ((sBlazinProjUpdates[p->work[0]])[p->mode[1]])(p);
}

static void BlazinProj_Die(BlazinProjectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void BlazinProj_BounceBallMode0(BlazinProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// 使われていない弾, 床で跳ね壁で折り返しながら進み, 壊されるか時間切れで消える
static void BlazinProj_BounceBallMode1(BlazinProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if ((p->body).status & BODY_STATUS_DEAD) {
    Coords32 c = p->pos;
    c.x -= PIXEL(8);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    c.x += PIXEL(8);
    c.y -= PIXEL(4);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 4));
        if (!(p->owner->flags & X_FLIP)) {
          VELOCITY(p)->x = 192;
          SET_FACING(p, FALSE);
        } else {
          VELOCITY(p)->x = -192;
          SET_FACING(p, TRUE);
        }
        VELOCITY(p)->y = -PIXEL(4);
        p->work[3] = 40;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        s32 dx, dy;
        if ((p->work[3] != 0) && (--p->work[3] == 0)) {
          Hitbox_SetDefs(&p->body, &sBlazinProjHitboxDefs[1]);
        }
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) {
          VELOCITY(p)->y = PIXEL(7);
        }
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy != 0) {
          p->pos.y += dy;
          VELOCITY(p)->y = -PIXEL(3);
        }
        if (VELOCITY(p)->x > 0) {
          dx = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
          if (dx != 0) {
            VELOCITY(p)->x = -VELOCITY(p)->x;
            SET_FACING(p, !(p->flags & X_FLIP));
            p->pos.x += dx;
          }
        } else {
          dx = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
          if (dx != 0) {
            VELOCITY(p)->x = -VELOCITY(p)->x;
            SET_FACING(p, !(p->flags & X_FLIP));
            p->pos.x += dx;
          }
        }
        UpdateSpriteAnimation(p);
        break;
      }
    }
  }
}

static void BlazinProj_ChainBurnerFlameMode0(BlazinProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// チェーンバーナーの炎, 減速しながら大きくなり, 40 フレームで消える
static void BlazinProj_ChainBurnerFlameMode1(BlazinProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      SetSpriteTableChara(p);
      p->delay = Q8(1);
      (p->spr).mag.x = p->delay;
      (p->spr).mag.y = p->delay;
      SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 1));
      p->speed = PIXEL(4);
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
      p->work[2] = 40;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->speed += Q8_MUL_FLOOR(-p->speed, Q8(0.04));
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
      p->delay += Q8_MUL_FLOOR(Q8(1.75) - p->delay, Q8(0.08));
      (p->spr).mag.x = p->delay;
      (p->spr).mag.y = p->delay;
      if ((p->delay > Q8(1.625)) && (p->work[3] == 0)) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sBlazinProjHitboxDefs[9]);
      }
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void BlazinProj_TailFlameBallMode0(BlazinProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// 尻尾から目標の床へ 54 フレームで届く放物線を描いて飛び, 着弾すると火柱になる
static void BlazinProj_TailFlameBallMode1(BlazinProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 tx;
      SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 2));
      tx = UNK_COORD(p)->x;
      p->work[2] = 54;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((64 * p->work[2] * p->work[2] / 2 - (UNK_COORD(p)->y - p->pos.y)) / p->work[2]);
      p->work[2]--;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      } else if ((p->body).status & BODY_STATUS_HIT) {
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      } else {
        TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
        if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 3));
      Hitbox_SetDefs(&p->body, &sBlazinProjHitboxDefs[5]);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void BlazinProj_EXFireBallMode0(BlazinProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// フィアスプリンクラーの火の玉, 発射口から出て一度減速し, また加速して飛ぶ
static void BlazinProj_EXFireBallMode1(BlazinProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteTableChara(p);
      (p->spr).mag.x = Q8(1);
      (p->spr).mag.y = Q8(1);
      p->angle = p->angle_b4;
      SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 1));
      p->speed = PIXEL(1);
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
      p->work[2] = 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->delay <= 0) || (--p->delay <= 0)) {
        p->speed += Q8_MUL_FLOOR(-p->speed, Q8(0.141));
        UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
        UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
        p->pos.x += UNK_COORD(p)->x;
        p->pos.y += UNK_COORD(p)->y;
      }
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 255;
        p->mode[2]++;
      } else if ((p->body).status & BODY_STATUS_HIT) {
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        break;
      } else {
        TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
        if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
          break;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if ((p->delay <= 0) || (--p->delay <= 0)) {
        p->speed += Q8_MUL_FLOOR(PIXEL(3) - p->speed, Q8(0.19));
        UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
        UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
        p->pos.x += UNK_COORD(p)->x;
        p->pos.y += UNK_COORD(p)->y;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      } else if ((p->body).status & BODY_STATUS_HIT) {
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      } else {
        TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
        if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
  }
}

static void BlazinProj_FrillBoomerangMode0(BlazinProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// フリルブーメラン, 壁や床で 4 回跳ね返ってから Blazin のもとへ戻る
// 残差は case 2 で p->owner を読み直す 1 命令だけ, こちらは先頭の判定で読んだ値を使い回す
// 試済: 先頭判定の early return と if-else, q を局所変数に, 比較を > ENTITY_UPDATE に, 未: Tier C の残り
NON_MATCH void BlazinProj_FrillBoomerangMode1(BlazinProjectile* p) {
#ifdef NONMATCHING_C
  if (p->owner->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 5));
      p->speed = PIXEL(5);
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
      p->work[2] = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 bounced;
      s32 r[4];
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      bounced = FALSE;
      r[0] = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(8));
      r[1] = Collision_PushOutDown(p->pos.x, p->pos.y - PIXEL(8));
      r[2] = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
      r[3] = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
      if (r[0] != 0) {
        UNK_COORD(p)->y = -UNK_COORD(p)->y;
        p->pos.y += r[0];
        if (r[2] != 0) {
          p->pos.x += r[2];
          UNK_COORD(p)->x = -UNK_COORD(p)->x;
        } else if (r[3] != 0) {
          p->pos.x += r[3];
          UNK_COORD(p)->x = -UNK_COORD(p)->x;
        }
        bounced = TRUE;
      } else if (r[1] != 0) {
        UNK_COORD(p)->y = -UNK_COORD(p)->y;
        p->pos.y += r[1];
        if (r[2] != 0) {
          p->pos.x += r[2];
          UNK_COORD(p)->x = -UNK_COORD(p)->x;
        } else if (r[3] != 0) {
          p->pos.x += r[3];
          UNK_COORD(p)->x = -UNK_COORD(p)->x;
        }
        bounced = TRUE;
      } else if (r[2] != 0) {
        p->pos.x += r[2];
        UNK_COORD(p)->x = -UNK_COORD(p)->x;
        bounced = TRUE;
      } else if (r[3] != 0) {
        p->pos.x += r[3];
        UNK_COORD(p)->x = -UNK_COORD(p)->x;
        bounced = TRUE;
      }
      if (bounced == TRUE) {
        PlaySound(MUS_DUMMY);
        if (--p->work[2] == 0) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      s32 len, y;
      p->speed = PIXEL(5);
      VELOCITY(p)->x = (p->owner->pos).x - p->pos.x;
      y = p->pos.y + PIXEL(16);
      VELOCITY(p)->y = (p->owner->pos).y - y;
      len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->speed);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->speed);
      p->delay = len;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      p->delay -= p->speed;
      if (p->delay <= 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/BlazinProj_FrillBoomerangMode1.inc");
#endif
}

static const HitboxDef sBlazinProjHitboxDefs[14] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(1), PIXEL(-4), PIXEL(26), PIXEL(14)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 1,
           range : {PIXEL(1), PIXEL(-4), PIXEL(26), PIXEL(14)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(1), PIXEL(-4), PIXEL(26), PIXEL(14)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 4,
           attr : {atk : {element : ELEMENT_FLAME}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {element : ELEMENT_FLAME}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {element : ELEMENT_FLAME}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
           range : {PIXEL(0), PIXEL(-7), PIXEL(10), PIXEL(23)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {element : ELEMENT_FLAME}},
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [7] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 1,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {element : ELEMENT_FLAME}},
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
           range : {PIXEL(0), PIXEL(0), PIXEL(17), PIXEL(17)},
           },
    [10] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 1,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 1,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(20)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 4,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(20)},
           },
};  // 0x0836AD60
