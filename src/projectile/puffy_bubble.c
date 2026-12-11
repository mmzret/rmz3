#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "world.h"

static void PuffyBubble_Init(Projectile* p);
static void PuffyBubble_Update(Projectile* p);
static void PuffyBubble_Die(Projectile* p);
static const ProjectileFunc sPuffyBubbleModes[3];
static const HitboxDef sPuffyBubbleHitboxDefs[];

// 080ff080
static Coords32 sPuffySmallBubbleOffsets[5] = {
    {0,     0    },
    {4096,  4096 },
    {-4096, 4096 },
    {4096,  -4096},
    {-4096, -4096},
};

const ProjectileRoutine gPuffyBubbleRoutine = {
    [ENTITY_INIT] = (void*)PuffyBubble_Init,
    [ENTITY_UPDATE] = (void*)PuffyBubble_Update,
    [ENTITY_DIE] = (void*)PuffyBubble_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static Projectile* CreatePuffyBubbleBurst(Coords32* c, bool8 xflip) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_17);
    p->work[0] = xflip;
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[1] = 1;
  }
  return p;
}

static Projectile* CreatePuffySmallBubble(Coords32* c, u8 n) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_17);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[1] = 2;
  }
  return p;
}

Projectile* CreatePuffyBubble(Entity* e, Coords32* c1, Coords32* c2, bool8 isDirRight) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_17);
    p->work[0] = isDirRight;
    p->pos.x = c1->x, p->pos.y = c1->y;
    UNK_COORD(p)->x = c2->x, UNK_COORD(p)->y = c2->y;
    p->work[1] = 0;
    p->owner = (void*)e;
  }
  return p;
}

static void PuffyBubble_Init(Projectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  p->work[2] = 255;
  if (p->work[1] == 0) {
    LOAD_OBJECT_GRAPHIC(OM066_PUFFY_BUBBLE);
    INIT_BODY(p, &sPuffyBubbleHitboxDefs[0], 4, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0;
    p->mode[2] = 0;
    p->mode[3] = 0;
  } else if (p->work[1] == 1) {
    INIT_BODY(p, &sPuffyBubbleHitboxDefs[2], 4, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1;
    p->mode[2] = 0;
    p->mode[3] = 0;
  } else if (p->work[1] == 2) {
    INIT_BODY(p, &sPuffyBubbleHitboxDefs[3], 4, NULL);
    p->pos.x += sPuffySmallBubbleOffsets[p->work[0]].x;
    p->pos.y += sPuffySmallBubbleOffsets[p->work[0]].y;
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2;
    p->mode[2] = 0;
    p->mode[3] = 0;
  }
  PuffyBubble_Update(p);
}

static void PuffyBubble_Update(Projectile* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sPuffyBubbleModes[p->mode[1]])(p);
}

static void PuffyBubble_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 大きな泡, 親の頭上でふくらんでから前方へ弧を描いて跳ね, 撃たれるか壁か時間切れで割れて小さな泡を撒く
static void PuffyBubble_Big(Projectile* p) {
  u32* status = &(p->body).status;
  if (*status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 1));
    p->mode[2] = 4;
  } else if (*status & (BODY_STATUS_CANCELED | BODY_STATUS_HIT_GUARD)) {
    EXIT_BODY(p);
    SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 1));
    p->mode[2] = 4;
  } else if (*status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
    SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 1));
    p->mode[2] = 4;
  } else if (--p->work[2] == 0) {
    EXIT_BODY(p);
    SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 1));
    p->mode[2] = 4;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 0));
      p->work[3] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = (p->owner->pos).y - PIXEL(10);
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0) {
        p->work[3]--;
        if (p->work[3] != 0) {
          break;
        }
      }
      p->mode[2]++;
      break;
    }
    case 2: {
      s32 x;
      if (!(p->flags & X_FLIP)) {
        x = p->pos.x - PIXEL(64);
      } else {
        x = p->pos.x + PIXEL(64);
      }
      UNK_COORD(p)->x = 76;
      VELOCITY(p)->x = (x - p->pos.x) / UNK_COORD(p)->x;
      VELOCITY(p)->y = -(UNK_COORD(p)->x / 2) * PIXEL(0.0625);
      UNK_COORD(p)->x--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      bool8 popped;
      s32 x, y, push;
      TileAttr attr;
      VELOCITY(p)->y += PIXEL(0.0625);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      popped = FALSE;
      y = p->pos.y;
      x = (VELOCITY(p)->x < 0) ? p->pos.x - PIXEL(10) : p->pos.x + PIXEL(10);
      attr = Collision_GetAttrAt(x, y);
      if ((attr & 0xF) == SHAPE_BLOCK) {
        EXIT_BODY(p);
        SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 1));
        p->mode[2] = 4;
        popped = TRUE;
      }
      if (!popped) {
        x = p->pos.x;
        y = p->pos.y + PIXEL(4);
        push = Collision_PushOutUp(x, y);
        if (push != 0) {
          p->pos.y += push;
          p->mode[2] = 2;
        }
        x = p->pos.x;
        y = p->pos.y - PIXEL(4);
        push = Collision_PushOutDown(x, y);
        if (push != 0) {
          p->pos.y += push;
          VELOCITY(p)->y = -VELOCITY(p)->y;
        }
      }
      break;
    }
    case 4: {
      Coords32 c;
      s32 i;
      p->work[2] = 255;
      c.x = p->pos.x, c.y = p->pos.y - PIXEL(12);
      CreatePuffyBubbleBurst(&c, (p->flags & X_FLIP) != 0);
      c.x = p->pos.x + PIXEL(12), c.y = p->pos.y + PIXEL(12);
      CreatePuffyBubbleBurst(&c, !(p->flags & X_FLIP));
      c.x = p->pos.x - PIXEL(12), c.y = p->pos.y + PIXEL(12);
      CreatePuffyBubbleBurst(&c, (p->flags & X_FLIP) != 0);
      for (i = 0; i < 5; i++) {
        CreatePuffySmallBubble(&p->pos, i);
      }
      SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        PlaySound(SE_UNK_31);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 泡が割れたしぶき, アニメを流し終えたら消える
static void PuffyBubble_Burst(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 割れた後の小さな泡, 少しずつ遅くなりながら浮き上がり, 縮んで消える
static void PuffyBubble_Small(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 2));
      p->work[2] = 20;
      VELOCITY(p)->y = PIXEL(0.25);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y -= VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] != 0) {
          break;
        }
      }
      p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM066_PUFFY_BUBBLE, 3));
      p->work[2] = 20;
      VELOCITY(p)->y = PIXEL(0.125);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.y -= VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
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

static void PuffyBubble_Big(Projectile* p);
static void PuffyBubble_Burst(Projectile* p);
static void PuffyBubble_Small(Projectile* p);

static const ProjectileFunc sPuffyBubbleModes[3] = {
    PuffyBubble_Big,
    PuffyBubble_Burst,
    PuffyBubble_Small,
};  // 0x0836B3B4

static const HitboxDef sPuffyBubbleHitboxDefs[] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
};  // 0x0836B3C0
