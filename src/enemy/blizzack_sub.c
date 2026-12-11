#include "enemy/blizzack_sub.h"

#include "boss/blizzack.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "random.h"
#include "world_collision.h"

typedef void (*BlizzackSubFunc)(BlizzackSub*);

void CreateBlizzackParticle(Coords32*, u8, u8, s16, s16);
static const HitboxDef sBlizzackIcicleHitboxDefs[6];

static void BlizzackSub_Init(BlizzackSub*);
static void BlizzackSub_Update(BlizzackSub*);
static void BlizzackSub_Die(BlizzackSub*);

const EnemyRoutine gBlizzackSubRoutine = {
    [ENTITY_INIT] = (void*)BlizzackSub_Init,
    [ENTITY_UPDATE] = (void*)BlizzackSub_Update,
    [ENTITY_DIE] = (void*)BlizzackSub_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

BlizzackSub* CreateBlizzackSub(Entity* e, u8 kind, bool8 xflip) {
  BlizzackSub* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_BLIZZACK_SUB);
    p->work[0] = kind, p->work[1] = xflip;
    p->owner = e;
    p->pos = *(&e->pos);
    return p;
  } else {
    return NULL;
  }
}

static void BlizzackSub_InitHorn(BlizzackSub*);
static void BlizzackSub_InitIcicle(BlizzackSub*);
static void BlizzackSub_InitLowerBody(BlizzackSub*);

static void BlizzackSub_Init(BlizzackSub* p) {
  static const BlizzackSubFunc sBlizzackSubInitializers[3] = {
      BlizzackSub_InitHorn,
      BlizzackSub_InitIcicle,
      BlizzackSub_InitLowerBody,
  };
  (sBlizzackSubInitializers[(p->work)[0]])(p);
}

static void BlizzackSub_UpdateHorn(BlizzackSub*);
static void BlizzackSub_UpdateIcicle(BlizzackSub*);
static void BlizzackSub_UpdateLowerBody(BlizzackSub*);

static void BlizzackSub_Update(BlizzackSub* p) {
  static const BlizzackSubFunc sBlizzackSubUpdates[3] = {
      BlizzackSub_UpdateHorn,
      BlizzackSub_UpdateIcicle,
      BlizzackSub_UpdateLowerBody,
  };
  (sBlizzackSubUpdates[(p->work)[0]])(p);
}

static void BlizzackSub_DieHorn(BlizzackSub*);
static void BlizzackSub_ShatterIcicle(BlizzackSub*);
static void BlizzackSub_DieLowerBody(BlizzackSub*);

static void BlizzackSub_Die(BlizzackSub* p) {
  static const BlizzackSubFunc sBlizzackSubDeads[3] = {
      BlizzackSub_DieHorn,
      BlizzackSub_ShatterIcicle,
      BlizzackSub_DieLowerBody,
  };
  (sBlizzackSubDeads[(p->work)[0]])(p);
}

static void BlizzackSub_InitHorn(BlizzackSub* p) {
  Entity* q = p->owner;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, p->spriteAnimID);
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = q->uniqueID;
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->pos = q->pos;
  p->renderPrio = 23;
  p->mode[2] = 1;
  BlizzackSub_Update(p);
}

static void BlizzackSub_InitIcicle(BlizzackSub* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 9));
  SET_FACING(p, p->work[1]);
  p->pos.x = (p->flags & X_FLIP) ? Collision_FindRightWallX(p->pos.x, p->pos.y) : Collision_FindLeftWallX(p->pos.x, p->pos.y);
  p->work[2] = 0, p->work[3] = 0;
  VELOCITY(p)->y = 0;
  BlizzackSub_Update(p);
}

static void BlizzackSub_InitLowerBody(BlizzackSub* p) {
  Entity* q = p->owner;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 13));
  SET_FACING(p, p->work[1]);
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = q->uniqueID;
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = -PIXEL(1) / 2;
    UNK_COORD(p)->x = 2;
  } else {
    VELOCITY(p)->x = PIXEL(1) / 2;
    UNK_COORD(p)->x = -2;
  }
  p->work[2] = 0;
  BlizzackSub_Update(p);
}

// ブリザックの頭に重ねる氷の角, 炎で溶けている間は消え, 生え戻る直前は点滅する
static void BlizzackSub_UpdateHorn(BlizzackSub* p) {
  Blizzack* q = (Blizzack*)p->owner;
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, p->spriteAnimID);
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (q->hornTimer == 0) {
    p->flags |= DISPLAY;
  } else if (--q->hornTimer <= 31 && (q->hornTimer & 3) > 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->pos = q->pos;
  if (p->mode[3] != 0) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    BlizzackSub_Die(p);
  }
}

// 壁から伸びる氷柱, 氷の粒を出しながら 3 段階で伸び, ブリザックがこの技をやめたら 240 フレームで崩れる
static void BlizzackSub_UpdateIcicle(BlizzackSub* p) {
  Entity* q = p->owner;
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    BlizzackSub_ShatterIcicle(p);
    return;
  }
  if (p->mode[1] <= 3) {
    if (p->mode[1] <= 2) {
      p->work[3]++;
      if ((p->work[3] & 7) == 0) {
        Coords32 c;
        c = p->pos;
        // IDIOM(plus-minus-n)
        c.x += PIXEL((RANDOM(gRng) & 7) - 4);
        if (VELOCITY(p)->y & 1) {
          c.y -= PIXEL(VELOCITY(p)->y * 8);
        } else {
          c.y -= PIXEL((RANDOM(gRng) & 7) * 8);
        }
        VELOCITY(p)->y = (VELOCITY(p)->y + 1) & 7;
        CreateBlizzackParticle(&c, 0, 1, 0, 0);
      }
    }
    if (q->mode[1] != 11) {
      p->mode[1] = 4;
      p->work[2] = 240;
    }
  }
  switch (p->mode[1]) {
    case 0: {
      if (p->work[2]++ > 48) {
        p->flags |= DISPLAY;
        INIT_BODY(p, &sBlizzackIcicleHitboxDefs[0], 16, NULL);
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      if (p->work[2]++ > 32) {
        SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 10));
        Hitbox_SetDefs(&p->body, &sBlizzackIcicleHitboxDefs[2]);
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (p->work[2]++ > 32) {
        SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 11));
        Hitbox_SetDefs(&p->body, &sBlizzackIcicleHitboxDefs[4]);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      break;
    }
    case 4: {
      if (--p->work[2] == 0xFF) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        BlizzackSub_ShatterIcicle(p);
        return;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
}

// 横に滑りながら減速して止まり, 親の mode[3] が 3 を超えたら消える
static void BlizzackSub_UpdateLowerBody(BlizzackSub* p) {
  UpdateSpriteAnimation(p);
  if (p->mode[3] == 0) {
    p->pos.x += VELOCITY(p)->x;
    VELOCITY(p)->x += UNK_COORD(p)->x;
    if (p->work[2]++ > 64) {
      p->mode[3]++;
      p->work[2] = 0;
    }
  } else if (p->owner->mode[3] > 3) {
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void BlizzackSub_DieHorn(BlizzackSub* p) {
  EXIT_BODY(p);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 氷柱が砕けて, 下から 16 ドットおきに氷の粒を 5 つ飛ばして消える
static void BlizzackSub_ShatterIcicle(BlizzackSub* p) {
  s8 dir = (p->flags & X_FLIP) ? -1 : 1;
  Coords32 c;
  c = p->pos;
  CreateBlizzackParticle(&c, 1, 0, ((RANDOM(gRng) & 0x7F) + 0x80) * dir, -((RANDOM(gRng) & 0x3FF) + 0x100));
  c.y -= PIXEL(16);
  CreateBlizzackParticle(&c, 1, 2, ((RANDOM(gRng) & 0x7F) + 0x80) * dir, -((RANDOM(gRng) & 0x3FF) + 0x100));
  c.y -= PIXEL(16);
  CreateBlizzackParticle(&c, 1, 3, ((RANDOM(gRng) & 0xFF) + 0x100) * dir, -((RANDOM(gRng) & 0x3FF) + 0x100));
  c.y -= PIXEL(16);
  CreateBlizzackParticle(&c, 1, 3, ((RANDOM(gRng) & 0x7F) + 0x80) * dir, -((RANDOM(gRng) & 0x3FF) + 0x100));
  c.y -= PIXEL(16);
  CreateBlizzackParticle(&c, 1, 1, ((RANDOM(gRng) & 0xFF) + 0x100) * dir, -((RANDOM(gRng) & 0x3FF) + 0x100));
  c.y -= PIXEL(16);
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static void BlizzackSub_DieLowerBody(BlizzackSub* p) { SET_ENEMY_ROUTINE(p, ENTITY_EXIT); }

static const HitboxDef sBlizzackIcicleHitboxDefs[6] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     hitzone : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), -PIXEL(30), PIXEL(8), PIXEL(60)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {PIXEL(4), -PIXEL(30), PIXEL(8), PIXEL(60)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     hitzone : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), -PIXEL(29), PIXEL(16), PIXEL(62)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {PIXEL(8), -PIXEL(29), PIXEL(16), PIXEL(62)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     hitzone : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(11), -PIXEL(28), PIXEL(22), PIXEL(64)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {PIXEL(11), -PIXEL(28), PIXEL(22), PIXEL(64)},
     },
};
