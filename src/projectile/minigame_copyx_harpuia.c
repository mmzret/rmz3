#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "sound.h"
#include "stagerun.h"
#include "vfx/battle.h"
#include "world.h"

// コピーエックス と ハルピュイア の ミニゲームで使う弾
typedef struct MinigameProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[8];       // 0xB4
  bool8 hit;          // 0xBC, onHit で立つ, 当たった (属性の相性で勝った) か
  u8 unk_bd[7];       // 0xBD
} MinigameProjectile;
static_assert(sizeof(MinigameProjectile) == sizeof(Projectile));

typedef void (*MinigameProjectileFunc)(MinigameProjectile*);
static const MinigameProjectileFunc sMinigameProjUpdates[4];
static const HitboxDef sMinigameProjHitboxDefs[8];
static void MinigameProj_OnHitECrystal(HitboxBody* body, Coords32* r1, Coords32* r2);
static void MinigameProj_OnHitCopyXShot(HitboxBody* body, Coords32* r1, Coords32* r2);
static void MinigameProj_OnHitCopyXTarget(HitboxBody* body, Coords32* r1, Coords32* r2);

static void MinigameProj_Init(MinigameProjectile* p);
static void MinigameProj_Update(MinigameProjectile* p);
static void MinigameProj_Die(MinigameProjectile* p);

const ProjectileRoutine gMinigameProjectileRoutine = {
    [ENTITY_INIT] = (void*)MinigameProj_Init,
    [ENTITY_UPDATE] = (void*)MinigameProj_Update,
    [ENTITY_DIE] = (void*)MinigameProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080B18D4
Entity* CreateMinigameCopyXShot(Coords32* c1, Coords32* c2, u8 element) {
  MinigameProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_45);
    p->work[0] = 0, p->work[1] = element;
    p->pos.x = c1->x, p->pos.y = c1->y;
    UNK_COORD(p)->x = c2->x, UNK_COORD(p)->y = c2->y;
  }
  return (Entity*)p;
}

// 0x080B1934
MinigameProjectile* CreateMinigameCopyXTarget(void* q, Coords32* c, u8 kind) {
  MinigameProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_45);
    p->work[0] = 1, p->work[1] = kind;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = q;
  }
  return p;
}

// 0x080B1990
MinigameProjectile* CreateMinigameSpikedPillar(void* q, Coords32* c, u8 kind) {
  MinigameProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_45);
    p->work[0] = 2, p->work[1] = kind;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = q;
  }
  return p;
}

// 0x080B19EC
MinigameProjectile* CreateMinigameECrystal(void* q, Coords32* c, u8 kind) {
  MinigameProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_45);
    p->work[0] = 3, p->work[1] = kind;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = q;
  }
  return p;
}

static void MinigameProj_Init(MinigameProjectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 1) {
    SET_FACING(p, FALSE);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 2) {
    SET_FACING(p, FALSE);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 3) {
    SET_FACING(p, FALSE);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 255;
  p->hit = 0;
  MinigameProj_Update(p);
}

static void MinigameProj_Update(MinigameProjectile* p) { (sMinigameProjUpdates[p->mode[1]])(p); }

static void MinigameProj_Die(MinigameProjectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// ミニゲームでコピーエックスが撃つ属性弾, 横へまっすぐ飛び, 当たるか 60 フレームで消える
static void MinigameProj_CopyXShot(MinigameProjectile* p) {
  if (p->hit) {
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (!((p->body).status & BODY_STATUS_HIT) && (--p->work[2] == 0)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      EnableSpriteAnimation_Normal(p);
      p->angle = 0, (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      if (p->work[1] == CXMG_FLAME) {
        INIT_BODY(p, &sMinigameProjHitboxDefs[0], 1, NULL);
        SetSpriteAnimation(p, MOTION(OM091_COPYX_FIRE_SHOT, 0));
      } else if (p->work[1] == CXMG_THUNDER) {
        INIT_BODY(p, &sMinigameProjHitboxDefs[1], 1, NULL);
        SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 0));
      } else if (p->work[1] == CXMG_ICE) {
        INIT_BODY(p, &sMinigameProjHitboxDefs[2], 1, NULL);
        SetSpriteAnimation(p, MOTION(OM095_COPYX_CHARGE, 0));
      }
      HitboxBody_SetOnHit(MinigameProj_OnHitCopyXShot, &p->body);
      VELOCITY(p)->y = 0;
      VELOCITY(p)->x = PIXEL(5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// コピーエックスのミニゲームの的, 落ちて床を左へ進み, 床が切れたら落ちて消える, 相性の勝つ弾で壊れる
static void MinigameProj_CopyXTarget(MinigameProjectile* p) {
  if (p->hit) {
    Coords32 c;
    EXIT_BODY(p);
    c = p->pos;
    c.x += PIXEL(8);
    c.y += PIXEL(8);
    if (((HarpuiaMinigameState*)p->owner)->phase != 2) {
      ((HarpuiaMinigameState*)p->owner)->defeated++;
      PlaySound(SE_MINIGAME_SCORE);
    }
    PlaySound(SE_ENEMY_EXPLODE);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (--p->work[2] == 0) {
    if (((HarpuiaMinigameState*)p->owner)->life != 0) {
      ((HarpuiaMinigameState*)p->owner)->life--;
    }
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      p->angle = 0, (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      if (p->work[1] == CXMG_FLAME) {
        INIT_BODY(p, &sMinigameProjHitboxDefs[3], 1, NULL);
        SetSpriteAnimation(p, MOTION(OM014_CHIPICON, 8));
      } else if (p->work[1] == CXMG_THUNDER) {
        INIT_BODY(p, &sMinigameProjHitboxDefs[4], 1, NULL);
        SetSpriteAnimation(p, MOTION(OM014_CHIPICON, 7));
      } else if (p->work[1] == CXMG_ICE) {
        INIT_BODY(p, &sMinigameProjHitboxDefs[5], 1, NULL);
        SetSpriteAnimation(p, MOTION(OM014_CHIPICON, 9));
      }
      HitboxBody_SetOnHit(MinigameProj_OnHitCopyXTarget, &p->body);
      VELOCITY(p)->y = 0;
      VELOCITY(p)->x = -168;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      dy = Collision_PushOutUp(p->pos.x - PIXEL(8), p->pos.y + PIXEL(11));
      if (dy != 0) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (Collision_FindFloorY(p->pos.x + PIXEL(12), p->pos.y - PIXEL(16)) != p->pos.y + PIXEL(11)) {
        VELOCITY(p)->y = 0;
        VELOCITY(p)->x = -128;
        p->work[3] = 40;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0) {
        p->work[3]--;
        if (p->work[3] != 0) {
          break;
        }
      }
      if (((HarpuiaMinigameState*)p->owner)->life != 0) {
        ((HarpuiaMinigameState*)p->owner)->life--;
      }
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// ハルピュイアのミニゲームのトゲの柱 (OM243_SPIKED_PILLAR), 落とした先の床の高さと左右の床を見て, 置けない場所なら消える
static void MinigameProj_SpikedPillar(MinigameProjectile* p) {
  if (((HarpuiaMinigameState*)p->owner)->phase == 2) {
    p->work[2] = 255;
  }
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      EnableSpriteAnimation_Normal(p);
      y = p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (y < PIXEL(280)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        p->flags &= ~DISPLAY;
        return;
      }
      if (y < PIXEL(316)) {
        Collision_FindLeftWallX(p->pos.x, y - PIXEL(8));
        Collision_FindRightWallX(p->pos.x, p->pos.y - PIXEL(8));
        if ((Collision_FindFloorY(p->pos.x - PIXEL(32), p->pos.y - PIXEL(8)) > PIXEL(316)) || (Collision_FindFloorY(p->pos.x + PIXEL(32), p->pos.y - PIXEL(8)) > PIXEL(316))) {
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
          p->flags &= ~DISPLAY;
          return;
        }
      }
      p->renderPrio = 18;
      INIT_BODY(p, &sMinigameProjHitboxDefs[6], 1, NULL);
      SetSpriteAnimation(p, MOTION(OM243_SPIKED_PILLAR, 0));
      p->work[2] = 180;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == 1) {
        p->pos.x -= PIXEL(960);
      }
      UpdateSpriteAnimation(p);
      Camera_GetDistance(CAM, &p->pos);
      break;
    }
  }
}

// ミニゲームのエネルギー結晶, 取られたら取った数を増やし, 音を鳴らしながら消える
static void MinigameProj_ECrystal(MinigameProjectile* p) {
  if (((HarpuiaMinigameState*)p->owner)->phase == 2) {
    p->work[2] = 255;
  }
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if ((p->hit == 1) && (p->mode[2] != 2)) {
    ((HarpuiaMinigameState*)p->owner)->crystals++;
    PlaySound(SE_MINIGAME_SCORE);
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    p->work[2] = 16;
    p->mode[2] = 2;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      INIT_BODY(p, &sMinigameProjHitboxDefs[7], 1, MinigameProj_OnHitECrystal);
      SetSpriteAnimation(p, MOTION(OM170_ECRYSTAL, 4));
      p->work[2] = 180;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == 1) {
        p->pos.x -= PIXEL(960);
      }
      UpdateSpriteAnimation(p);
      Camera_GetDistance(CAM, &p->pos);
      break;
    }
    case 2: {
      if (p->work[2] % 4 == 0) {
        PlaySound(SE_GAIN_ECRYSTAL);
      }
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == 1) {
        p->pos.x -= PIXEL(960);
      }
      break;
    }
  }
}

static void MinigameProj_OnHitCopyXShot(HitboxBody* body, Coords32* r1, Coords32* r2) {
  bool32 win = FALSE;
  MinigameProjectile* p = (MinigameProjectile*)body->owner;
  MinigameProjectile* q = (MinigameProjectile*)body->opponent->owner;
  if ((p->work[1] == CXMG_FLAME) && (q->work[1] == CXMG_ICE)) {
    win = TRUE;
  }
  if ((p->work[1] == CXMG_THUNDER) && (q->work[1] == CXMG_FLAME)) {
    win = TRUE;
  }
  if ((p->work[1] == CXMG_ICE) && (q->work[1] == CXMG_THUNDER)) {
    win = TRUE;
  }
  p->hit = 1;
  if (win == TRUE) {
    p->hit = win;
  }
}

static void MinigameProj_OnHitCopyXTarget(HitboxBody* body, Coords32* r1, Coords32* r2) {
  bool32 win = FALSE;
  MinigameProjectile* p = (MinigameProjectile*)body->owner;
  MinigameProjectile* q = (MinigameProjectile*)body->opponent->owner;
  if ((q->work[1] == CXMG_FLAME) && (p->work[1] == CXMG_ICE)) {
    win = TRUE;
  }
  if ((q->work[1] == CXMG_THUNDER) && (p->work[1] == CXMG_FLAME)) {
    win = TRUE;
  }
  if ((q->work[1] == CXMG_ICE) && (p->work[1] == CXMG_THUNDER)) {
    win = TRUE;
  }
  if (win == TRUE) {
    p->hit = win;
  }
}

static void MinigameProj_OnHitECrystal(HitboxBody* body, Coords32* r1, Coords32* r2) {
  MinigameProjectile* p = (MinigameProjectile*)body->owner;
  if (body->opponent->hitDef->faction == FACTION_ALLY) {
    p->hit = 1;
  }
}

static const MinigameProjectileFunc sMinigameProjUpdates[4] = {
    MinigameProj_CopyXShot,
    MinigameProj_CopyXTarget,
    MinigameProj_SpikedPillar,
    MinigameProj_ECrystal,
};

static const HitboxDef sMinigameProjHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 2,
     attr : {atk : {element : ELEMENT_FLAME}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 2,
     attr : {atk : {element : ELEMENT_THUNDER}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 2,
     attr : {atk : {element : ELEMENT_ICE}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_ICE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0x000A5294},
     range : {PIXEL(8), PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0x0046318C},
     range : {PIXEL(8), PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0x004C6318},
     range : {PIXEL(8), PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(22), PIXEL(28), PIXEL(44)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
};
