#include "boss/anubis.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// アヌビステップ・ネクロマンセス3世 の 杖
typedef struct AnubisRod {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 orbitAngle;     // 0xB4, Anubis の周りを回る角度, 下位 16 ビットを角度として使う
  s32 hoverPhase;     // 0xB8, 上下の揺れの位相
  u8 unk_bc[8];       // 0xBC
} AnubisRod;
static_assert(sizeof(AnubisRod) == sizeof(Projectile));

typedef void (*AnubisRodFunc)(AnubisRod*);

void CreateAnubisSand(s32 x, s32 y, u8 kind);

static void AnubisRod_Init(AnubisRod* p);
static void AnubisRod_Update(AnubisRod* p);
static void AnubisRod_Die(AnubisRod* p);

const ProjectileRoutine gAnubisRodRoutine = {
    [ENTITY_INIT] = (void*)AnubisRod_Init,
    [ENTITY_UPDATE] = (void*)AnubisRod_Update,
    [ENTITY_DIE] = (void*)AnubisRod_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateAnubisRod(Entity* e) {
  AnubisRod* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_20);
    p->work[0] = 0;
    p->owner = (void*)e;
  }
}

// 周りの床に砂しぶきを 4 つ散らす
void AnubisRod_SplashSand(AnubisRod* p) {
  s32 i;
  for (i = 0; i < 4; i++) {
    // FAKEMATCH(plus-minus-n)
    s32 x = p->pos.x;
    s32 y;
    x -= PIXEL(16);
    x += (RANDOM(gRng) & 0x1FFF);
    y = Collision_FindFloorY(x, p->pos.y);
    if (((y - p->pos.y) >= -PIXEL(24)) && ((y - p->pos.y) < PIXEL(24))) {
      CreateAnubisSand(x, y, 1);
    }
  }
}

// Anubis の周りを回る角度と揺れに合わせて位置と前後の描画順を決める
static void AnubisRod_Orbit(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  u16 angle = p->orbitAngle;
  if (q->flags & X_FLIP) {
    angle = -angle;
  }
  // FAKEMATCH(staged-store)
  p->pos.x = q->pos.x;
  p->pos.x += Q8_MUL(SIN(angle >> 8), -PIXEL(24));
  if ((s16)(angle - 0x4000) >= 0) {
    p->renderPrio = 23;
  } else {
    p->renderPrio = 25;
  }
  // FAKEMATCH(staged-store)
  p->pos.y = q->pos.y;
  p->pos.y += SIN(p->hoverPhase >> 8) << 2;
  p->pos.y += Q8_MUL(COS(angle >> 8), -PIXEL(4));
}

// 0x080A5048
static void AnubisRod_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static const HitboxDef sAnubisRodHitboxDefs[];
static const u8 sAnubisRodInitModes[];

static void AnubisRod_Init(AnubisRod* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sAnubisRodInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sAnubisRodHitboxDefs[0], 1, AnubisRod_OnHit);
  AnubisRod_Update(p);
}

static void AnubisRod_PreUpdateNop(AnubisRod* _);
static void AnubisRod_Intro(AnubisRod* p);
static void AnubisRod_Hold(AnubisRod* p);
static void AnubisRod_PrepareThrow(AnubisRod* p);
static void AnubisRod_Fly(AnubisRod* p);
static void AnubisRod_Return(AnubisRod* p);
static void AnubisRod_PrepareCrawl(AnubisRod* p);
static void AnubisRod_Crawl(AnubisRod* p);
static void AnubisRod_Sink(AnubisRod* p);
static void AnubisRod_Emerge(AnubisRod* p);
static void AnubisRod_Raise(AnubisRod* p);

static void AnubisRod_Update(AnubisRod* p) {
  static const AnubisRodFunc sAnubisRodPreUpdates[10] = {
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
      AnubisRod_PreUpdateNop,
  };  // 0x0836BA50
  static const AnubisRodFunc sAnubisRodModes[10] = {
      AnubisRod_Intro,
      AnubisRod_Hold,
      AnubisRod_PrepareThrow,
      AnubisRod_Fly,
      AnubisRod_Return,
      AnubisRod_PrepareCrawl,
      AnubisRod_Crawl,
      AnubisRod_Sink,
      AnubisRod_Emerge,
      AnubisRod_Raise,
  };  // 0x0836BA78

  Entity* q = (Entity*)p->owner;
  if ((q->mode[0] >= ENTITY_DIE) && (p->mode[1] != 7)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
  (sAnubisRodPreUpdates[p->mode[1]])(p);
  (sAnubisRodModes[p->mode[1]])(p);
}

static void AnubisRod_Die(AnubisRod* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void AnubisRod_PreUpdateNop(AnubisRod* _) {}

// 登場時に杖を Anubis の手元まで回して持たせる
static void AnubisRod_Intro(AnubisRod* p) {
  switch (p->mode[2]) {
    case 0: {
      p->orbitAngle = 0;
      p->hoverPhase = 0x2000;
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(OM073_ANUBIS_ROD, 0));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->orbitAngle += 0x100;
      if (p->orbitAngle >= 0x4000) {
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      AnubisRod_Orbit(p);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// Anubis の手元で一緒に揺れ, 合図が来たらその動きに移る
static void AnubisRod_Hold(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[2]);
      EnableSpriteAnimation_Normal(p);
      SET_FACING(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(OM073_ANUBIS_ROD, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->hoverPhase += 512;
      AnubisRod_Orbit(p);
      UpdateSpriteAnimation(p);
      p->renderPrio = 23;
      if (q->signals & ANUBIS_THROW_ROD) {
        p->mode[1] = 2;
        p->mode[2] = 0;
      }
      if (q->signals & ANUBIS_SPIN_ROD) {
        p->mode[1] = 5;
        p->mode[2] = 0;
      }
      if (q->signals & ANUBIS_IN_SAND) {
        p->mode[1] = 7;
        p->mode[2] = 0;
      }
      if (q->signals & ANUBIS_RAISE_ROD) {
        p->mode[1] = 9;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// 手元へ寄って回り, ゼロの足元へ向きを合わせてから投げる
static void AnubisRod_PrepareThrow(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  s32 dx, dy;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[1]);
      p->renderPrio = 23;
      EnableSpriteAnimation_Rotatable(p);
      SET_FACING(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(OM073_ANUBIS_ROD, 1));
      p->work[2] = 0;
      p->work[3] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      dx = q->pos.x - p->pos.x;
      dy = q->pos.y - p->pos.y;
      p->pos.x += dx * 256 / 448;
      p->pos.y += dy * 256 / 448;
      p->work[2] += 0x10;
      p->angle = p->work[2];
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      s32 x = pZero2->pos.x;
      dx = x - p->pos.x;
      dy = Collision_FindFloorY(x, p->pos.y) - p->pos.y;
      p->work[2] = (ArcTan2(dx >> 8, dy >> 8) >> 8) + 0x40;
      if (p->flags & X_FLIP) {
        p->work[2] = -p->work[2];
      }
      p->angle = p->work[2];
      p->work[3] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[3] == 0) {
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 投げられた向きに飛んで床に当たり, 呼び戻されるまでその場で回る
static void AnubisRod_Fly(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      u8 angle;
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM073_ANUBIS_ROD, 1));
      angle = p->work[2];
      if (p->flags & X_FLIP) {
        angle = -angle;
      }
      angle -= 0x40;
      VELOCITY(p)->x = Q8_MUL(COS(angle), PIXEL(2.75));
      VELOCITY(p)->y = Q8_MUL(SIN(angle), PIXEL(2.75));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(16)) < 0) {
        p->mode[2]++;
      }
      p->work[2] += 0x10;
      p->angle = p->work[2];
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[3] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2] += 0x10;
      p->angle = p->work[2];
      UpdateSpriteAnimation(p);
      if (q->signals & ANUBIS_CALL_ROD) {
        p->mode[1] = 4;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// 呼び戻されて弧を描いて Anubis のもとへ戻り, 回しながら手に持ち直す
static void AnubisRod_Return(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[1]);
      if (q->signals & ANUBIS_WAIT_ROD) {
        s32 x, tx;
        n = p->pos.y;
        n -= q->pos.y;
        n = Sqrt(n / 8);
        VELOCITY(p)->y = -(n * 16);
        UNK_COORD(p)->y = 16;
        p->work[3] = n;
        x = q->pos.x;
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = x - PIXEL(24);
        VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(24) * 2 : 0;
        VELOCITY(p)->x -= p->pos.x;
        VELOCITY(p)->x = VELOCITY(p)->x / n;
      } else {
        s32 x;
        n = p->pos.y;
        n -= q->pos.y;
        n = Sqrt(n / 8);
        VELOCITY(p)->y = -(n * 16);
        UNK_COORD(p)->y = 16;
        p->work[3] = n;
        x = (q->arena).x;
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = x - PIXEL(76);
        VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(76) * 2 : 0;
        VELOCITY(p)->x -= p->pos.x;
        VELOCITY(p)->x = VELOCITY(p)->x / p->work[3];
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      p->work[2] += 0x10;
      p->angle = p->work[2];
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->hoverPhase = 0;
      p->orbitAngle = 0x4000;
      VELOCITY(p)->y = p->work[2] << 8;
      n = 0x20000 - VELOCITY(p)->y;
      n = Sqrt(n / 64);
      VELOCITY(p)->x = n << 7;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += VELOCITY(p)->x;
      VELOCITY(p)->x -= 128;
      if (VELOCITY(p)->x < 0) {
        VELOCITY(p)->y = 0;
        p->mode[1] = 1;
        p->mode[2] = 0;
        q->signals &= ~ANUBIS_CALL_ROD;
        q->signals &= ~ANUBIS_WAIT_ROD;
      }
      p->angle = VELOCITY(p)->y >> 8;
      AnubisRod_Orbit(p);
      p->renderPrio = 23;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// Spin Crawler の前に Anubis の手元へ寄り, 回転を速めていく
static void AnubisRod_PrepareCrawl(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[2]);
      p->renderPrio = 23;
      EnableSpriteAnimation_Rotatable(p);
      SET_FACING(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(OM073_ANUBIS_ROD, 1));
      p->work[2] = 0;
      p->work[3] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      {
        s32 dx = q->pos.x - p->pos.x;
        s32 dy = q->pos.y - p->pos.y;
        p->pos.x += dx / 6;
        p->pos.y += dy / 6;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (++p->work[3] > 19) {
        p->mode[1] = 6;
        p->mode[2] = 0;
      }
      if (p->work[3] > 16) {
        p->work[2] += 16;
      } else {
        p->work[2] += p->work[3];
      }
      p->angle = p->work[2];
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 床や壁を這って進み (Spin Crawler), 部屋の端まで行ったら戻る
static void AnubisRod_Crawl(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  s32 dx, a, b;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[1]);
      VELOCITY(p)->y = PIXEL(2.75);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        a = Collision_PushOutUp(p->pos.x - PIXEL(16), p->pos.y + PIXEL(16));
        b = Collision_PushOutUp(p->pos.x + PIXEL(16), p->pos.y + PIXEL(16));
        if ((a != 0) || (b != 0)) {
          p->mode[2]++;
        }
      } else {
        if (p->flags & X_FLIP) {
          a = Collision_PushOutLeft(p->pos.x + PIXEL(16), p->pos.y + PIXEL(16));
        } else {
          a = Collision_PushOutRight(p->pos.x - PIXEL(16), p->pos.y + PIXEL(16));
        }
        if (a == 0) {
          p->mode[2]++;
        }
      }
      p->work[2] += 0x10;
      p->angle = p->work[2];
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(2.75);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2.75) * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      if (p->flags & X_FLIP) {
        a = Collision_FindFloorY(p->pos.x + PIXEL(16), p->pos.y + PIXEL(16));
        b = Collision_FindFloorY(p->pos.x - PIXEL(16), p->pos.y + PIXEL(16));
      } else {
        a = Collision_FindFloorY(p->pos.x - PIXEL(16), p->pos.y + PIXEL(16));
        b = Collision_FindFloorY(p->pos.x + PIXEL(16), p->pos.y + PIXEL(16));
      }
      if (a - p->pos.y < -PIXEL(24)) {
        VELOCITY(p)->y = -PIXEL(2.75);
        p->mode[2] = 1;
      } else if ((a - p->pos.y > PIXEL(24)) && (b - p->pos.y > PIXEL(24))) {
        VELOCITY(p)->y = PIXEL(2.75);
        p->mode[2] = 1;
      } else {
        a = Collision_FindFloorY(p->pos.x, p->pos.y + PIXEL(16));
        if (a - p->pos.y < PIXEL(24)) {
          p->pos.y = a - PIXEL(16);
        }
      }
      p->work[2] += 0x10;
      p->angle = p->work[2];
      UpdateSpriteAnimation(p);
      break;
    }
  }
  dx = p->pos.x - (q->arena).x;
  if (((dx < -PIXEL(88)) && !(p->flags & X_FLIP)) || ((dx > PIXEL(88)) && (p->flags & X_FLIP))) {
    p->mode[1] = 4;
    p->mode[2] = 0;
  }
}

// 落ちて砂に潜り, 出てくる合図を待つ, Anubis が倒れていたら消える
static void AnubisRod_Sink(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[1]);
      EnableSpriteAnimation_Rotatable(p);
      SET_FACING(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(OM073_ANUBIS_ROD, 1));
      p->renderPrio = 23;
      p->work[2] = 0;
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      p->work[3] += p->work[2];
      p->angle = p->work[3];
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_PushOutUp(p->pos.x, p->pos.y) < 0) {
        AnubisRod_SplashSand(p);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[0]);
      p->flags &= ~DISPLAY;
      if (q->signals & ANUBIS_EMERGE) {
        p->mode[1] = 8;
        p->mode[2] = 0;
      }
      if (q->mode[0] >= ENTITY_DIE) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 砂から跳び上がって回りながら手元に戻る
static void AnubisRod_Emerge(AnubisRod* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[1]);
      AnubisRod_SplashSand(p);
      p->flags |= DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y -= VELOCITY(p)->y;
      VELOCITY(p)->y -= 64;
      p->work[3] -= p->work[2];
      if (--p->work[2] == 0) {
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      p->angle = p->work[3];
      break;
    }
  }
}

// Pantheon Zombie を呼ぶために杖を掲げて回し, 減速しきったら手元に戻す
static void AnubisRod_Raise(AnubisRod* p) {
  Anubis* q = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisRodHitboxDefs[2]);
      VELOCITY(p)->x = Sqrt(1024) << 5;
      p->orbitAngle = 0x4000;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->orbitAngle += VELOCITY(p)->x;
      if (p->orbitAngle > 0x30000) {
        VELOCITY(p)->x -= 32;
      }
      if (VELOCITY(p)->x <= 0) {
        q->signals &= ~ANUBIS_RAISE_ROD;
        p->orbitAngle = 0x4000;
        p->mode[1] = 1;
        p->mode[2] = 1;
      }
      AnubisRod_Orbit(p);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sAnubisRodHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(46)},
     },
};  // 0x0836BAA0

static const u8 sAnubisRodInitModes[4] = {0, 0, 0, 0};
