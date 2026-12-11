#include "boss/deathtanz.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "vfx.h"
#include "world.h"

typedef struct DeathtanzRock {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 hp;              // 0xB4, 残り耐久, 0 になると崩れる (土台が Deathtanz.rockHp を写し, 積んだ岩は土台のものを見る)
  u8 unk_b5[15];      // 0xB5
} DeathtanzRock;
static_assert(sizeof(DeathtanzRock) == sizeof(Enemy));

typedef void (*DeathtanzRockFunc)(DeathtanzRock*);

static void DeathtanzRock_Init(DeathtanzRock*);
static void DeathtanzRock_Update(DeathtanzRock*);
static bool8 DeathtanzRock_CheckDeath(DeathtanzRock*);
static void DeathtanzRock_Die(DeathtanzRock*);

const EnemyRoutine gDeathtanzRockRoutine = {
    [ENTITY_INIT] = (void*)DeathtanzRock_Init,
    [ENTITY_UPDATE] = (void*)DeathtanzRock_Update,
    [ENTITY_DIE] = (void*)DeathtanzRock_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void nop_0807a6f8(DeathtanzRock*);

static const DeathtanzRockFunc sDeathtanzRockUpdates1[3] = {
    nop_0807a6f8,
    nop_0807a6f8,
    nop_0807a6f8,
};

static void DeathtanzRock_Mode0(DeathtanzRock*);
static void DeathtanzRock_Mode1(DeathtanzRock*);
static void DeathtanzRock_Mode2(DeathtanzRock*);

static const DeathtanzRockFunc sDeathtanzRockUpdates2[3] = {
    DeathtanzRock_Mode0,
    DeathtanzRock_Mode1,
    DeathtanzRock_Mode2,
};

static void DeathtanzRock_Death0(DeathtanzRock*);

static const DeathtanzRockFunc sDeathtanzRockDeads[1] = {
    DeathtanzRock_Death0,
};

static const HitboxDef sDeathtanzRockHitboxDefs[9] = {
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
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(18), PIXEL(32), PIXEL(44)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(18), PIXEL(32), PIXEL(44)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(32), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(10), PIXEL(32), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(16)},
     },
};

static const s16 sDeathtanzRockStackY[3] = {
    -0xC00,
    -0x1800,
    -0x2000,
};

static const u8 sDeathtanzRockInitModes[2] = {0, 1};
static const u8 sDeathtanzRockHitboxIdx[4] = {0, 5, 3, 1};

static const MotionID sDeathtanzRockMotions1[3] = {
    MOTION(OM054_DEATHTANZ_ROCK, 2),
    MOTION(OM054_DEATHTANZ_ROCK, 1),
    MOTION(OM054_DEATHTANZ_ROCK, 0),
};

static const s16 sDeathtanzRockStackY2[3] = {
    -0xC00,
    -0x1800,
    -0x2000,
};

static const u16 sDeathtanzRockFlyAngles[3] = {104, 128, 152};

static const MotionID sDeathtanzRockMotions2[3] = {
    MOTION(OM054_DEATHTANZ_ROCK, 4),
    MOTION(OM054_DEATHTANZ_ROCK, 5),
    MOTION(OM054_DEATHTANZ_ROCK, 5),
};

// デスタンツが落とす岩, 土台の岩 (work[0] = 0) とその上に積む 3 つの岩 (work[0] = 1) を作る
void CreateDeathtanzRock(Entity* e, s32 x, s32 y, u8 n) {
  s32 i;
  DeathtanzRock* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_DEATHTANZ_ROCK);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->owner = e;
    p->work[2] = n;
  }
  for (i = 0; i < 3; i++) {
    DeathtanzRock* q = AllocEntityLast(gEnemyHeaderPtr);
    if (q != NULL) {
      INIT_ENEMY_ROUTINE(q, ENEMY_DEATHTANZ_ROCK);
      q->work[0] = 1;
      q->pos.x = x, q->pos.y = y + sDeathtanzRockStackY[i];
      q->owner = (Entity*)p;
      q->work[2] = n;
      q->work[3] = i;
    }
  }
}

static void DeathtanzRock_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static bool8 DeathtanzRock_CheckDeath(DeathtanzRock* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    DeathtanzRock_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void DeathtanzRock_Init(DeathtanzRock* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sDeathtanzRockInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == 0) {
    INIT_BODY(p, sDeathtanzRockHitboxDefs, 20, NULL);
    p->hp = 3;
  } else {
    INIT_BODY(p, sDeathtanzRockHitboxDefs, 6, NULL);
  }
  HitboxBody_SetOnHit(DeathtanzRock_OnHit, &p->body);
  DeathtanzRock_Update(p);
}

static void DeathtanzRock_Update(DeathtanzRock* p) {
  bool8 killed = DeathtanzRock_CheckDeath(p);
  if (!killed) {
    (sDeathtanzRockUpdates1[p->mode[1]])(p);
    (sDeathtanzRockUpdates2[p->mode[1]])(p);
  }
}

static void DeathtanzRock_Die(DeathtanzRock* p) { (sDeathtanzRockDeads[p->mode[1]])(p); }

static void nop_0807a6f8(DeathtanzRock* p) {}

// 土台の岩: 落ちて止まると揺れを起こし, 耐久に応じて当たり判定を変え, 耐久が 0 になったら点滅して崩れる
static void DeathtanzRock_Mode0(DeathtanzRock* p) {
  Deathtanz* q = (Deathtanz*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      Hitbox_SetDefs(&p->body, &sDeathtanzRockHitboxDefs[1]);
      SET_FACING(p, p->work[2]);
      VELOCITY(p)->y = 0;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM054_DEATHTANZ_ROCK, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->hp = q->rockHp;
      if (p->hp == 0) p->mode[2]++;
      Hitbox_SetDefs(&p->body, &sDeathtanzRockHitboxDefs[sDeathtanzRockHitboxIdx[p->hp]]);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > (q->home).y) {
        if (p->work[3] == 0) {
          PlaySound(SE_UNK_41);
          p->work[3] = 1;
          AppendQuake(4, &p->pos);
        }
        p->pos.y = (q->home).y;
        if (q->mode[0] > ENTITY_UPDATE) {
          SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          p->mode[1] = 0;
          break;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      EXIT_BODY(p);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 0;
      }
      if (p->work[2] <= 29) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      break;
    }
  }
}

// 積んだ岩: 土台に乗って動き, 土台の耐久が自分の段まで減ったら崩れて飛ぶ (モード 2)
static void DeathtanzRock_Mode1(DeathtanzRock* p) {
  DeathtanzRock* q = (DeathtanzRock*)p->owner;
  if (q->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = q->uniqueID;
      SET_FACING(p, p->work[2]);
      SetSpriteAnimation(p, sDeathtanzRockMotions1[p->work[3]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (q->hp == p->work[3]) p->mode[1] = 2, p->mode[2] = 0;
      if (p->work[3] >= q->hp) {
        p->renderPrio = 23;
      } else {
        p->renderPrio = 25;
      }
      p->pos.x = q->pos.x;
      // FAKEMATCH(staged-store)
      p->pos.y = q->pos.y;
      p->pos.y += sDeathtanzRockStackY2[p->work[3]];
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 崩れた岩: 段ごとの角度へ飛んで, 地形に当たったら砕ける
static void DeathtanzRock_Mode2(DeathtanzRock* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzRockHitboxDefs[7]);
      VELOCITY(p)->x = COS(sDeathtanzRockFlyAngles[p->work[3]]) * 3;
      if (p->work[2]) VELOCITY(p)->x = -VELOCITY(p)->x;
      VELOCITY(p)->y = -SIN(sDeathtanzRockFlyAngles[p->work[3]]) * 3;
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->uniqueID;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void DeathtanzRock_Death0(DeathtanzRock* p) {
  Coords32 c;
  EXIT_BODY(p);
  if (p->work[0] == 1) {
    c.x = p->pos.x;
    c.y = p->pos.y;
    FUN_080b7ffc((Entity*)p, &c, (MotionID*)sDeathtanzRockMotions2, 3);
  }
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}
