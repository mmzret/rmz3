#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct HellbatProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4;          // 0xB4
  u8 variant;         // 0xB5, 種類ごとの引数, コウモリでは跳ぶ高さの段階, 火花では後から増えた方か
  u8 distance;        // 0xB6, コウモリが飛ぶ距離の段階
  u8 unk_b7;          // 0xB7
  u8 unk_b8[4];       // 0xB8
  s32 unk_bc;         // 0xBC
  u8 unk_c0[4];       // 0xC0
} HellbatProjectile;
static_assert(sizeof(HellbatProjectile) == sizeof(Projectile));

// Entity.work[0]
enum {
  HELLBAT_PROJ_BAT = 0,
  HELLBAT_PROJ_ECHO_WAVE,
  HELLBAT_PROJ_THUNDER_BALL,
  HELLBAT_PROJ_CREEPER_BALL,
  HELLBAT_PROJ_CREEPER_SPARK,
};

static const HitboxDef sHellbatProjHitboxDefs[9];

static void HellbatProj_Init(HellbatProjectile* p);
static void HellbatProj_Update(HellbatProjectile* p);
static void HellbatProj_Die(HellbatProjectile* p);

const ProjectileRoutine gHellbatProjectileRoutine = {
    [ENTITY_INIT] = (void*)HellbatProj_Init,
    [ENTITY_UPDATE] = (void*)HellbatProj_Update,
    [ENTITY_DIE] = (void*)HellbatProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

typedef void (*HellbatProjectileFunc)(HellbatProjectile*);
Entity* CreateHellbatBatDebris(Coords32*, u8, MotionID, u32);
Entity* CreateHellbatElectricBeam(Entity*, Coords32*, u8, u8);
Entity* CreateHellbatEchoRing(Entity*, Coords32*, u8, bool8);

HellbatProjectile* CreateHellbatBat(Entity* hellbat, Coords32* c, u8 variant, u8 distance) {
  HellbatProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_15);
    p->work[0] = 0;
    p->variant = variant;
    p->distance = distance;
    p->pos = *c;
    p->owner = hellbat;
  }
  return p;
}

HellbatProjectile* CreateHellbatEchoWave(Entity* hellbat, Coords32* c, u8 variant) {
  HellbatProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_15);
    p->work[0] = 1;
    p->variant = variant;
    p->pos = *c;
    p->owner = hellbat;
  }
  return p;
}

HellbatProjectile* CreateHellbatThunderBall(Entity* hellbat, Coords32* c, u8 variant) {
  HellbatProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_15);
    p->work[0] = 2;
    p->variant = variant;
    p->pos = *c;
    p->owner = hellbat;
  }
  return p;
}

HellbatProjectile* CreateHellbatCreeperBall(Entity* hellbat, Coords32* c, u8 variant) {
  HellbatProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_15);
    p->work[0] = 3;
    p->variant = variant;
    p->pos = *c;
    p->owner = hellbat;
  }
  return p;
}

HellbatProjectile* CreateHellbatCreeperSpark(Entity* hellbat, Coords32* c, u8 variant) {
  HellbatProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_15);
    p->work[0] = 4;
    p->variant = variant;
    p->pos = *c;
    p->owner = hellbat;
  }
  return p;
}

static void HellbatProj_Init(HellbatProjectile* p) {
  p->work[2] = 0xFF;
  if (p->work[0] == HELLBAT_PROJ_BAT) {
    EnableSpriteAnimation_Normal(p);
    INIT_BODY(p, &sHellbatProjHitboxDefs[0], 4, NULL);
  } else if (p->work[0] == HELLBAT_PROJ_ECHO_WAVE) {
    EnableSpriteAnimation_Normal(p);
    p->work[2] = 0;
    p->unk_bc = 0;
    EnableSpriteAnimation_Normal(p);
    p->angle = 0, (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
    INIT_BODY(p, &sHellbatProjHitboxDefs[5], 1, NULL);
  } else if (p->work[0] == HELLBAT_PROJ_THUNDER_BALL) {
    EnableSpriteAnimation_Normal(p);
    INIT_BODY(p, &sHellbatProjHitboxDefs[2], 1, NULL);
  } else if (p->work[0] == HELLBAT_PROJ_CREEPER_BALL) {
    EnableSpriteAnimation_Affine(p);
    p->angle = 0, (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
    INIT_BODY(p, &sHellbatProjHitboxDefs[3], 1, NULL);
  } else if (p->work[0] == HELLBAT_PROJ_CREEPER_SPARK) {
    EnableSpriteAnimation_Normal(p);
    INIT_BODY(p, &sHellbatProjHitboxDefs[3], 1, NULL);
  }

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  HellbatProj_Update(p);
}

static const HellbatProjectileFunc* const sHellbatProjModes[5];

static void HellbatProj_Update(HellbatProjectile* p) { (sHellbatProjModes[p->work[0]][p->mode[1]])(p); }

static void HellbatProj_Die(HellbatProjectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void HellbatProj_BatMode0(HellbatProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// コウモリ, 距離の段階に合わせた放物線で Hellbat の前へ跳び, 斬られたら破片を散らして消える
static void HellbatProj_BatMode1(HellbatProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if ((p->body).status & BODY_STATUS_DEAD) {
    u32 n = RANDOM(gRng) & 3;
    Coords32 c;
    c = p->pos;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    CreateHellbatBatDebris(&c, 0, MOTION(CM170_HELLBAT_BAT, 2), n);
    CreateHellbatBatDebris(&c, 1, MOTION(CM170_HELLBAT_BAT, 2), n);
    PlaySound(SE_ENEMY_EXPLODE);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      s32 x, h;
      p->work[2] = 120;
      SetSpriteAnimation(p, MOTION(CM170_HELLBAT_BAT, 0));
      if (p->distance == 0) {
        p->work[3] = 18;
        UNK_COORD(p)->x = PIXEL(64);
      } else if (p->distance == 1) {
        p->work[3] = 26;
        UNK_COORD(p)->x = PIXEL(96);
      } else if (p->distance == 2) {
        p->work[3] = 34;
        UNK_COORD(p)->x = PIXEL(128);
      } else {
        p->work[3] = 42;
        UNK_COORD(p)->x = PIXEL(160);
      }
      if (!(p->owner->flags & X_FLIP)) {
        x = p->pos.x - UNK_COORD(p)->x;
        SET_FACING(p, FALSE);
      } else {
        x = p->pos.x + UNK_COORD(p)->x;
        SET_FACING(p, TRUE);
      }
      VELOCITY(p)->x = (x - p->pos.x) / p->work[3];
      if (p->distance == 0) {
        UNK_COORD(p)->y = 76;
      } else if (p->distance == 1) {
        UNK_COORD(p)->y = 56;
      } else if (p->distance == 2) {
        UNK_COORD(p)->y = 38;
      } else {
        UNK_COORD(p)->y = 20;
      }
      h = Q8_MUL_FLOOR(UNK_COORD(p)->y, Q8(1)) * (p->work[3] * ((p->work[3] + 1) >> 1));
      if (p->variant == 0) {
        VELOCITY(p)->y = h / p->work[3] * 304 >> 8;
      } else if (p->variant == 1) {
        VELOCITY(p)->y = h / p->work[3] * 368 >> 8;
      } else if (p->variant == 2) {
        VELOCITY(p)->y = h / p->work[3] * 464 >> 8;
      } else {
        VELOCITY(p)->y = h / p->work[3] * 608 >> 8;
      }
      p->work[3]--;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += Q8_MUL_FLOOR(-UNK_COORD(p)->y, Q8(1));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] != 0) {
        p->work[3]--;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM170_HELLBAT_BAT, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += Q8_MUL_FLOOR(-UNK_COORD(p)->y, Q8(1));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] != 0) {
        p->work[3]--;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void HellbatProj_EchoWaveMode0(HellbatProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// エコーウェーブ, 斜めに飛んで壁や画面の上端で跳ね返り, 8 フレームごとに輪を残し, 2 回跳ねたら縮んで消える
static void HellbatProj_EchoWaveMode1(HellbatProjectile* p) {
  if (p->unk_bc > 0) {
    p->unk_bc--;
  }
  if (p->owner->mode[0] >= ENTITY_DIE) {
    EXIT_BODY(p);
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->work[3] = 0;
      UNK_COORD(p)->x = 0;
      if (p->variant == 0) {
        VELOCITY(p)->x = SIN(0xCA) * 2;
        VELOCITY(p)->y = COS(0xCA) * 2;
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 6));
        SET_FACING(p, FALSE);
        Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[5]);
      } else if (p->variant == 1) {
        VELOCITY(p)->x = SIN(0xB6) * 2;
        VELOCITY(p)->y = COS(0xB6) * 2;
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 6));
        SET_FACING(p, TRUE);
        Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[5]);
      } else if (p->variant == 2) {
        VELOCITY(p)->x = SIN(0x4A) * 2;
        VELOCITY(p)->y = COS(0x4A) * 2;
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 6));
        SET_FACING(p, FALSE);
        Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[5]);
      } else if (p->variant == 3) {
        VELOCITY(p)->x = SIN(0x36) * 2;
        VELOCITY(p)->y = COS(0x36) * 2;
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 6));
        SET_FACING(p, TRUE);
        Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[5]);
      } else if (p->variant == 4) {
        VELOCITY(p)->x = SIN(0x8A) * 2;
        VELOCITY(p)->y = COS(0x8A) * 2;
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 10));
        SET_FACING(p, TRUE);
        Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[6]);
      } else if (p->variant == 5) {
        VELOCITY(p)->x = SIN(0x76) * 2;
        VELOCITY(p)->y = COS(0x76) * 2;
        SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 10));
        SET_FACING(p, FALSE);
        Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[6]);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool32 hit = FALSE;
      s32 push[4];
      s32 kind;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      kind = p->variant;
      if (kind < 4) {
        if (VELOCITY(p)->y < 0) {
          push[0] = FALSE;
          if (p->pos.y < CAM->pos.y - PIXEL(80)) {
            push[0] = TRUE;
          }
          push[1] = Collision_PushOutLeft(p->pos.x, p->pos.y);
          push[2] = Collision_PushOutRight(p->pos.x, p->pos.y);
          if ((push[1] != 0) && (VELOCITY(p)->x > 0)) {
            p->pos.x += push[1];
            VELOCITY(p)->x = -VELOCITY(p)->x;
            hit = TRUE;
          } else if ((push[2] != 0) && (VELOCITY(p)->x < 0)) {
            p->pos.x += push[2];
            VELOCITY(p)->x = -VELOCITY(p)->x;
            hit = TRUE;
          } else if (push[0] != 0) {
            p->pos.y += push[0];
            VELOCITY(p)->y = -VELOCITY(p)->y;
            hit = TRUE;
          }
        } else {
          push[0] = Collision_PushOutUp(p->pos.x, p->pos.y);
          push[1] = Collision_PushOutLeft(p->pos.x, p->pos.y);
          push[2] = Collision_PushOutRight(p->pos.x, p->pos.y);
          if ((push[1] != 0) && (VELOCITY(p)->x > 0)) {
            p->pos.x += push[1];
            VELOCITY(p)->x = -VELOCITY(p)->x;
            hit = TRUE;
          } else if ((push[2] != 0) && (VELOCITY(p)->x < 0)) {
            p->pos.x += push[2];
            VELOCITY(p)->x = -VELOCITY(p)->x;
            hit = TRUE;
          } else if (push[0] != 0) {
            p->pos.y += push[0];
            VELOCITY(p)->y = -VELOCITY(p)->y;
            hit = TRUE;
          }
        }
      } else {
        if (VELOCITY(p)->x > 0) {
          push[0] = Collision_PushOutUp(p->pos.x, p->pos.y);
          push[1] = FALSE;
          if (p->pos.y < CAM->pos.y - PIXEL(80)) {
            push[1] = TRUE;
          }
          push[2] = Collision_PushOutLeft(p->pos.x, p->pos.y);
          if ((push[1] != 0) && (VELOCITY(p)->y < 0)) {
            p->pos.y += push[1];
            VELOCITY(p)->y = -VELOCITY(p)->y;
            hit = TRUE;
          } else if ((push[2] != 0) && (VELOCITY(p)->y > 0)) {
            p->pos.y += push[2];
            VELOCITY(p)->y = -VELOCITY(p)->y;
            hit = TRUE;
          } else if (push[0] != 0) {
            p->pos.x += push[0];
            VELOCITY(p)->x = -VELOCITY(p)->x;
            hit = TRUE;
          }
        } else {
          push[0] = Collision_PushOutUp(p->pos.x, p->pos.y);
          push[1] = FALSE;
          if (p->pos.y < CAM->pos.y - PIXEL(80)) {
            push[1] = TRUE;
          }
          push[2] = Collision_PushOutRight(p->pos.x, p->pos.y);
          if ((push[1] != 0) && (VELOCITY(p)->y < 0)) {
            p->pos.y += push[1];
            VELOCITY(p)->y = -VELOCITY(p)->y;
            hit = TRUE;
          } else if ((push[2] != 0) && (VELOCITY(p)->y > 0)) {
            p->pos.y += push[2];
            VELOCITY(p)->y = -VELOCITY(p)->y;
            hit = TRUE;
          } else if (push[0] != 0) {
            p->pos.x += push[0];
            VELOCITY(p)->x = -VELOCITY(p)->x;
            hit = TRUE;
          }
        }
      }
      if (hit == TRUE) {
        p->work[2]++;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      if (p->work[2] > 1) {
        UNK_COORD(p)->x = 255;
        EXIT_BODY(p);
        p->mode[2]++;
      }
      if (++p->work[3] % 8 == 0) {
        CreateHellbatEchoRing((Entity*)p, &p->pos, kind, (p->flags & X_FLIP) != 0);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      (p->spr).mag.x = UNK_COORD(p)->x;
      (p->spr).mag.y = UNK_COORD(p)->x;
      if (UNK_COORD(p)->x > 0) {
        UNK_COORD(p)->x -= 32;
      }
      if (UNK_COORD(p)->x <= 32) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void HellbatProj_ThunderBallMode0(HellbatProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// サンダーボール, 横へ加速して進み壁で跳ね返る, 200 フレームで消える
static void HellbatProj_ThunderBallMode1(HellbatProjectile* p) {
  if ((p->owner->mode[0] < ENTITY_DIE) && (--p->work[2] == 0)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = 0;
      if (!(p->owner->flags & X_FLIP)) {
        VELOCITY(p)->x = -18;
      } else {
        VELOCITY(p)->x = 18;
      }
      p->work[2] = 200;
      SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx;
      UNK_COORD(p)->x += VELOCITY(p)->x;
      if (abs(UNK_COORD(p)->x) > PIXEL(3)) {
        UNK_COORD(p)->x -= VELOCITY(p)->x;
      }
      p->pos.x += UNK_COORD(p)->x;
      if (p->owner->mode[0] >= ENTITY_DIE) {
        if (UNK_COORD(p)->x > 0) {
          dx = Collision_PushOutLeft(p->pos.x, p->pos.y);
        } else {
          dx = Collision_PushOutRight(p->pos.x, p->pos.y);
        }
        if (dx != 0) {
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      } else {
        if (UNK_COORD(p)->x > 0) {
          dx = Collision_PushOutLeft(p->pos.x, p->pos.y);
        } else {
          dx = Collision_PushOutRight(p->pos.x, p->pos.y);
        }
        if (dx != 0) {
          p->pos.x += dx;
          UNK_COORD(p)->x = -UNK_COORD(p)->x;
          VELOCITY(p)->x = -VELOCITY(p)->x;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void HellbatProj_CreeperBallMode0(HellbatProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// クリーパーボール, 床に落ちて電撃を立ててから左右に分かれて床を這い, 壁を昇って画面の上へ出たら縮んで消える
static void HellbatProj_CreeperBallMode1(HellbatProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    EXIT_BODY(p);
  }
  switch (p->mode[2]) {
    case 0: {
      if (p->variant == 1) {
        p->flags &= ~DISPLAY;
        p->work[3] = 1;
        p->mode[2] = 3;
        break;
      }
      SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 3));
      SET_YFLIP(p, TRUE);
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(1);
      VELOCITY(p)->y = PIXEL(3.5);
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      break;
    }
    case 1: {
      s32 dy;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(16));
      if (dy != 0) {
        Coords32 c;
        p->pos.y += dy;
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateHellbatElectricBeam((Entity*)p, &c, 0, 1);
        p->work[3] = 0;
        p->work[2] = 1;
        p->flags &= ~DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        Coords32 c;
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateHellbatCreeperBall(p->owner, &c, 1);
        p->flags |= DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 5));
      Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[4]);
      SET_YFLIP(p, FALSE);
      if (p->work[3] == 1) {
        VELOCITY(p)->x = PIXEL(3);
      } else {
        VELOCITY(p)->x = -PIXEL(3);
      }
      p->flags |= DISPLAY;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(4));
      UNK_COORD(p)->x = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      s32 dx;
      p->pos.x += VELOCITY(p)->x;
      UNK_COORD(p)->x += VELOCITY(p)->x;
      if ((abs(UNK_COORD(p)->x) > PIXEL(20)) && (p->work[2] == 0)) {
        HellbatProjectile* q;
        p->work[2] = 1;
        q = CreateHellbatCreeperSpark((Entity*)p, &p->pos, 0);
        VELOCITY(q)->x = VELOCITY(p)->x;
      }
      UpdateSpriteAnimation(p);
      if (p->work[3] == 1) {
        dx = Collision_PushOutLeft(p->pos.x + PIXEL(4), p->pos.y);
      } else {
        dx = Collision_PushOutRight(p->pos.x - PIXEL(4), p->pos.y);
      }
      if (dx != 0) {
        p->pos.x += dx;
        VELOCITY(p)->y = -PIXEL(3);
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      bool32 above;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      above = p->pos.y < CAM->pos.y - PIXEL(80);
      if (above) {
        p->pos.y += above;
        UNK_COORD(p)->x = 255;
        EXIT_BODY(p);
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      (p->spr).mag.x = UNK_COORD(p)->x;
      (p->spr).mag.y = UNK_COORD(p)->x;
      if (UNK_COORD(p)->x > 0) {
        UNK_COORD(p)->x -= 32;
      }
      if (UNK_COORD(p)->x <= 32) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void HellbatProj_CreeperSparkMode0(HellbatProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// クリーパーの火花, 床を横へ走り, 20 px 進んだら後ろに 1 つ増やし, 壁に当たったら壁を昇る
static void HellbatProj_CreeperSparkMode1(HellbatProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM169_HELLBAT_LASER, 5));
      Hitbox_SetDefs(&p->body, &sHellbatProjHitboxDefs[4]);
      SET_YFLIP(p, FALSE);
      if (VELOCITY(p)->x > 0) {
        p->pos.x -= PIXEL(20);
      } else {
        p->pos.x += PIXEL(20);
      }
      UNK_COORD(p)->x = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx;
      p->pos.x += VELOCITY(p)->x;
      UNK_COORD(p)->x += VELOCITY(p)->x;
      if ((p->variant == 0) && (abs(UNK_COORD(p)->x) > PIXEL(20)) && (p->work[3] == 0)) {
        HellbatProjectile* q;
        p->work[3] = 1;
        q = CreateHellbatCreeperSpark((Entity*)p, &p->pos, 1);
        VELOCITY(q)->x = VELOCITY(p)->x;
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x > 0) {
        dx = Collision_PushOutLeft(p->pos.x + PIXEL(4), p->pos.y);
      } else {
        dx = Collision_PushOutRight(p->pos.x - PIXEL(4), p->pos.y);
      }
      if (dx != 0) {
        p->pos.x += dx;
        VELOCITY(p)->y = -PIXEL(3);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void HellbatProj_BatMode0(HellbatProjectile* p);
static void HellbatProj_BatMode1(HellbatProjectile* p);

static const HellbatProjectileFunc sHellbatProjBatModes[2] = {
    HellbatProj_BatMode0,
    HellbatProj_BatMode1,
};

static void HellbatProj_EchoWaveMode0(HellbatProjectile* p);
static void HellbatProj_EchoWaveMode1(HellbatProjectile* p);

static const HellbatProjectileFunc sHellbatProjEchoWaveModes[2] = {
    HellbatProj_EchoWaveMode0,
    HellbatProj_EchoWaveMode1,
};

static void HellbatProj_ThunderBallMode0(HellbatProjectile* p);
static void HellbatProj_ThunderBallMode1(HellbatProjectile* p);

static const HellbatProjectileFunc sHellbatProjThunderBallModes[2] = {
    HellbatProj_ThunderBallMode0,
    HellbatProj_ThunderBallMode1,
};

static void HellbatProj_CreeperBallMode0(HellbatProjectile* p);
static void HellbatProj_CreeperBallMode1(HellbatProjectile* p);

static const HellbatProjectileFunc sHellbatProjCreeperBallModes[2] = {
    HellbatProj_CreeperBallMode0,
    HellbatProj_CreeperBallMode1,
};

static void HellbatProj_CreeperSparkMode0(HellbatProjectile* p);
static void HellbatProj_CreeperSparkMode1(HellbatProjectile* p);

static const HellbatProjectileFunc sHellbatProjCreeperSparkModes[2] = {
    HellbatProj_CreeperSparkMode0,
    HellbatProj_CreeperSparkMode1,
};

static const HellbatProjectileFunc* const sHellbatProjModes[5] = {
    sHellbatProjBatModes,
    sHellbatProjEchoWaveModes,
    sHellbatProjThunderBallModes,
    sHellbatProjCreeperBallModes,
    sHellbatProjCreeperSparkModes,
};

static const HitboxDef sHellbatProjHitboxDefs[9] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 1,
     range : {PIXEL(0), -PIXEL(2), PIXEL(20), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(2), PIXEL(20), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {element : ELEMENT_THUNDER}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 5,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(11), PIXEL(30)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 5,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(10)},
     },
};  // 0x0836B264
