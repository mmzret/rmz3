#include "enemy/top_gabyoall.h"

#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef void (*TopGabyoallFunc)(TopGabyoall*);

static const HitboxDef sEnemy14HitboxDefs[];
static const Coords32 sEnemy14ElementCoords[];

static void TopGabyoall_Init(TopGabyoall* p);
static void TopGabyoall_Update(TopGabyoall* p);
void TopGabyoall_Die(TopGabyoall* p);
void TopGabyoall_OnHit(HitboxBody*, Coords32*, Coords32*);

const EnemyRoutine gTopGabyoallRoutine = {
    [ENTITY_INIT] = (void*)TopGabyoall_Init,
    [ENTITY_UPDATE] = (void*)TopGabyoall_Update,
    [ENTITY_DIE] = (void*)TopGabyoall_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

TopGabyoall* CreateTopGabyoall(Coords32* c, u8 r1, u8 r2) {
  TopGabyoall* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_TOP_GABYOALL);
    p->work[0] = r1;
    p->work[1] = r2;
    p->pos = *c;
    return p;
  } else {
    return NULL;
  }
}

void TopGabyoall_InitKind0(TopGabyoall* p);
void TopGabyoall_InitKind1(TopGabyoall* p);
void TopGabyoall_InitKind2(TopGabyoall* p);
void TopGabyoall_InitKind3(TopGabyoall* p);

static void TopGabyoall_Init(TopGabyoall* p) {
  static const TopGabyoallFunc sEnemy14Initializers[4] = {
      TopGabyoall_InitKind0,
      TopGabyoall_InitKind1,
      TopGabyoall_InitKind2,
      TopGabyoall_InitKind3,
  };
  (sEnemy14Initializers[p->work[0]])(p);
}

void TopGabyoall_Mode0(TopGabyoall* p);
void TopGabyoall_Mode1(TopGabyoall* p);
void TopGabyoall_Mode2(TopGabyoall* p);
void TopGabyoall_Mode3(TopGabyoall* p);

static const TopGabyoallFunc sEnemy14Updates[4] = {
    TopGabyoall_Mode0,
    TopGabyoall_Mode1,
    TopGabyoall_Mode2,
    TopGabyoall_Mode3,
};  // 0x08366960

static void TopGabyoall_Update(TopGabyoall* p) {
  if (p->work[1] == 2) {
    if ((pZero2 != NULL) && ((ZERO_B4(pZero2)->input).raw & KEY_EVENT)) {
      return;
    }
  } else if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->shouldDie) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    return;
  }

  if ((MOTION_VALUE(p) != MOTION(OM021_TOP_GABYOALL, 3)) && ((p->body).status & BODY_STATUS_WHITE)) {
    if (p->elfx == NULL) {
      p->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sEnemy14ElementCoords[p->work[0]]);
      if (p->elfx != NULL) {
        Hitbox_SetDefs(&p->body, &sEnemy14HitboxDefs[1 + (p->work[0] & 2)]);
      }
    }
  }

  if (p->elfx != NULL) {
    SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
    UpdateSpriteAnimation(p);
    if (Element_IsEffectDone(p->elfx)) {
      p->elfx = NULL;
      Hitbox_SetDefs(&p->body, &sEnemy14HitboxDefs[p->work[0] & 2]);
      p->mode[1] = 0, p->mode[2] = 0;
    }
    return;
  }

  if (!IsFrozen(p)) (sEnemy14Updates[p->work[0]])(p);
}

// 煙を出して消える
void TopGabyoall_Die(TopGabyoall* p) {
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  PlaySound(SE_ENEMY_EXPLODE);
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 床を這う種類, ゼロの方を向いて床に置く
void TopGabyoall_InitKind0(TopGabyoall* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sEnemy14HitboxDefs[0], 256, TopGabyoall_OnHit);
  p->elfx = NULL;
  if (pZero2->pos.x > p->pos.x) {
    VELOCITY(p)->x = 128;
    SET_FACING(p, TRUE);
  } else {
    VELOCITY(p)->x = -128;
    SET_FACING(p, FALSE);
  }
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->shouldDie = 0;
  p->work[2] = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 1;
  TopGabyoall_Update(p);
}

// 天井を這う種類, 上下を返してゼロの方を向いて天井に置く
void TopGabyoall_InitKind1(TopGabyoall* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sEnemy14HitboxDefs[0], 256, TopGabyoall_OnHit);
  SET_YFLIP(p, TRUE);
  p->elfx = NULL;
  if (pZero2->pos.x > p->pos.x) {
    VELOCITY(p)->x = 128;
    SET_FACING(p, TRUE);
  } else {
    VELOCITY(p)->x = -128;
    SET_FACING(p, FALSE);
  }
  p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->shouldDie = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 1;
  TopGabyoall_Update(p);
}

// 左の壁を這う種類, 90 度回して左の壁に置く
void TopGabyoall_InitKind2(TopGabyoall* p) {
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sEnemy14HitboxDefs[2], 256, TopGabyoall_OnHit);
  SET_FACING(p, FALSE);
  p->angle = 64;
  p->elfx = NULL;
  VELOCITY(p)->y = 128;
  p->pos.x = Collision_FindLeftWallX(p->pos.x, p->pos.y);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->shouldDie = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 1;
  TopGabyoall_Update(p);
}

// 右の壁を這う種類, 90 度回して右の壁に置く
void TopGabyoall_InitKind3(TopGabyoall* p) {
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sEnemy14HitboxDefs[2], 256, TopGabyoall_OnHit);
  SET_FACING(p, TRUE);
  p->angle = 64;
  p->elfx = NULL;
  VELOCITY(p)->y = 128;
  p->pos.x = Collision_FindRightWallX(p->pos.x, p->pos.y);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->shouldDie = 0;
  p->work[2] = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 1;
  TopGabyoall_Update(p);
}

// 床を這い, ゼロと同じ高さにいる間は速く走る, 足元の先が 8px 以上ずれるか home から 48px 離れると向きを変える
void TopGabyoall_Mode0(TopGabyoall* p) {
  s32 dy;
  switch (p->mode[1]) {
    case 0: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
        if (VELOCITY(p)->x > 0) {
          VELOCITY(p)->x = PIXEL(0.5);
        } else {
          VELOCITY(p)->x = -PIXEL(0.5);
        }
        p->mode[2]++;
      }
      if ((p->pos.y >> 8) == (pZero2->pos.y >> 8)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
    case 1: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 1));
        if (VELOCITY(p)->x > 0) {
          VELOCITY(p)->x = PIXEL(2.5);
        } else {
          VELOCITY(p)->x = -PIXEL(2.5);
        }
        p->mode[2]++;
      }
      if ((p->pos.y >> 8) != (pZero2->pos.y >> 8)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
    case 2: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 3));
        p->work[2] = 64;
        p->mode[2]++;
      }
      if (p->work[2]-- == 0) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
  if (p->mode[1] == 2) return;
  p->pos.x += VELOCITY(p)->x;
  if (p->work[1] == 2) {
    p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
    if (VELOCITY(p)->x > 0) {
      dy = p->pos.y - Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(10), p->pos.y);
    } else {
      dy = p->pos.y - Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(10), p->pos.y);
    }
  } else {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (VELOCITY(p)->x > 0) {
      dy = p->pos.y - Collision_FindFloorY(p->pos.x + PIXEL(10), p->pos.y);
    } else {
      dy = p->pos.y - Collision_FindFloorY(p->pos.x - PIXEL(10), p->pos.y);
    }
  }
  if (abs(dy) > PIXEL(8)) {
    VELOCITY(p)->x = -VELOCITY(p)->x;
  } else if (p->work[1] == 1) {
    if (VELOCITY(p)->x > 0) {
      if ((p->home).x - p->pos.x < -PIXEL(48)) VELOCITY(p)->x = -VELOCITY(p)->x;
    } else {
      if ((p->home).x - p->pos.x > PIXEL(48)) VELOCITY(p)->x = -VELOCITY(p)->x;
    }
  }
}

// 天井を這い, ゼロが真下 40px の高さ付近にいる間は速く走る, 足元の先が 8px 以上ずれるか home から 48px 離れると向きを変える
void TopGabyoall_Mode1(TopGabyoall* p) {
  s32 y = p->pos.y + PIXEL(40);
  s32 dy = y - pZero2->pos.y;
  switch (p->mode[1]) {
    case 0: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
        if (VELOCITY(p)->x > 0) {
          VELOCITY(p)->x = PIXEL(0.5);
        } else {
          VELOCITY(p)->x = -PIXEL(0.5);
        }
        p->mode[2]++;
      }
      if (abs(dy) < PIXEL(4)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
    case 1: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 1));
        if (VELOCITY(p)->x > 0) {
          VELOCITY(p)->x = PIXEL(2.5);
        } else {
          VELOCITY(p)->x = -PIXEL(2.5);
        }
        p->mode[2]++;
      }
      if (abs(dy) >= PIXEL(4)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
    case 2: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 3));
        p->work[2] = 64;
        p->mode[2]++;
      }
      if (p->work[2]-- == 0) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
  if (p->mode[1] == 2) return;
  p->pos.x += VELOCITY(p)->x;
  if (VELOCITY(p)->x > 0) {
    dy = p->pos.y - Collision_FindCeilingY(p->pos.x + PIXEL(10), p->pos.y);
  } else {
    dy = p->pos.y - Collision_FindCeilingY(p->pos.x - PIXEL(10), p->pos.y);
  }
  if (abs(dy) > PIXEL(8)) {
    VELOCITY(p)->x = -VELOCITY(p)->x;
  } else if (p->work[1] == 1) {
    if (VELOCITY(p)->x > 0) {
      if ((p->home).x - p->pos.x < -PIXEL(48)) VELOCITY(p)->x = -VELOCITY(p)->x;
    } else {
      if ((p->home).x - p->pos.x > PIXEL(48)) VELOCITY(p)->x = -VELOCITY(p)->x;
    }
  }
}

// 壁を上下に這い, ゼロが横 16px 以内にいる間は速く走る, 先の壁が途切れるか home から 48px 離れると向きを変える
void TopGabyoall_Mode2(TopGabyoall* p) {
  s32 dx = p->pos.x - pZero2->pos.x;
  switch (p->mode[1]) {
    case 0: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
        if (VELOCITY(p)->y > 0) {
          VELOCITY(p)->y = PIXEL(0.5);
        } else {
          VELOCITY(p)->y = -PIXEL(0.5);
        }
        p->mode[2]++;
      }
      if (abs(dx) < PIXEL(16)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
    case 1: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 1));
        if (VELOCITY(p)->y > 0) {
          VELOCITY(p)->y = PIXEL(2.5);
        } else {
          VELOCITY(p)->y = -PIXEL(2.5);
        }
        p->mode[2]++;
      }
      if (abs(dx) >= PIXEL(16)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
    case 2: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 3));
        p->work[2] = 64;
        p->mode[2]++;
      }
      if (p->work[2]-- == 0) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
  if (p->mode[1] == 2) return;
  dx = 0;
  p->pos.y += VELOCITY(p)->y;
  if (VELOCITY(p)->y > 0) {
    if (Collision_GetAttrAt(p->pos.x + PIXEL(1), p->pos.y + PIXEL(12)) != 0) {
      dx = PIXEL(16);
    } else {
      dx = p->pos.x - Collision_FindLeftWallX(p->pos.x, p->pos.y + PIXEL(12));
    }
  } else if (p->work[1] == 2) {
    if (p->pos.y < CAM->pos.y - PIXEL(80)) dx = PIXEL(16);
  } else {
    if (Collision_GetAttrAt(p->pos.x + PIXEL(1), p->pos.y - PIXEL(12)) != 0) {
      dx = PIXEL(16);
    } else {
      dx = p->pos.x - Collision_FindLeftWallX(p->pos.x, p->pos.y - PIXEL(12));
    }
  }
  if (abs(dx) > PIXEL(8)) {
    VELOCITY(p)->y = -VELOCITY(p)->y;
  } else if (p->work[1] == 1) {
    if (VELOCITY(p)->y > 0) {
      if ((p->home).y - p->pos.y < -PIXEL(48)) VELOCITY(p)->y = -VELOCITY(p)->y;
    } else {
      if ((p->home).y - p->pos.y > PIXEL(48)) VELOCITY(p)->y = -VELOCITY(p)->y;
    }
  }
}

// Mode2 の左右逆, 右向きの壁を上下に這う
void TopGabyoall_Mode3(TopGabyoall* p) {
  s32 dx = p->pos.x - pZero2->pos.x;
  switch (p->mode[1]) {
    case 0: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 0));
        if (VELOCITY(p)->y > 0) {
          VELOCITY(p)->y = PIXEL(0.5);
        } else {
          VELOCITY(p)->y = -PIXEL(0.5);
        }
        p->mode[2]++;
      }
      if (abs(dx) < PIXEL(16)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
    case 1: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 1));
        if (VELOCITY(p)->y > 0) {
          VELOCITY(p)->y = PIXEL(2.5);
        } else {
          VELOCITY(p)->y = -PIXEL(2.5);
        }
        p->mode[2]++;
      }
      if (abs(dx) >= PIXEL(16)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
    case 2: {
      if (p->mode[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM021_TOP_GABYOALL, 3));
        p->work[2] = 64;
        p->mode[2]++;
      }
      if (p->work[2]-- == 0) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
  if (p->mode[1] == 2) return;
  dx = 0;
  p->pos.y += VELOCITY(p)->y;
  if (VELOCITY(p)->y > 0) {
    if (Collision_GetAttrAt(p->pos.x - PIXEL(1), p->pos.y + PIXEL(12)) != 0) {
      dx = PIXEL(16);
    } else {
      dx = p->pos.x - Collision_FindRightWallX(p->pos.x, p->pos.y + PIXEL(12));
    }
  } else if (p->work[1] == 2) {
    if (p->pos.y < CAM->pos.y - PIXEL(80)) dx = PIXEL(16);
  } else {
    if (Collision_GetAttrAt(p->pos.x - PIXEL(1), p->pos.y - PIXEL(12)) != 0) {
      dx = PIXEL(16);
    } else {
      dx = p->pos.x - Collision_FindRightWallX(p->pos.x, p->pos.y - PIXEL(12));
    }
  }
  if (abs(dx) > PIXEL(8)) {
    VELOCITY(p)->y = -VELOCITY(p)->y;
  } else if (p->work[1] == 1) {
    if (VELOCITY(p)->y > 0) {
      if ((p->home).y - p->pos.y < -PIXEL(48)) VELOCITY(p)->y = -VELOCITY(p)->y;
    } else {
      if ((p->home).y - p->pos.y > PIXEL(48)) VELOCITY(p)->y = -VELOCITY(p)->y;
    }
  }
}

// 0x08070000
void TopGabyoall_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & (BODY_STATUS_WHITE | BODY_STATUS_HIT_NO_DAMAGE)) {
    Entity* p = (Entity*)body->owner;
    if (p->mode[1] != 2) {
      p->mode[1] = 2, p->mode[2] = 0;
    } else {
      p->work[2] = 64;
    }
  }
}

static const HitboxDef sEnemy14HitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(24), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : NO_DAMAGE,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(8), PIXEL(24), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(12), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : NO_DAMAGE,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(8), PIXEL(12), PIXEL(24)},
     },
};  // 0x08366970

static const Coords32 sEnemy14ElementCoords[4] = {
    {PIXEL(0), -PIXEL(8)},
    {PIXEL(0), -PIXEL(8)},
    {PIXEL(0), -PIXEL(8)},
    {PIXEL(0), PIXEL(8) },
};
