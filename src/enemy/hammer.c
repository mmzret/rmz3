#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "stage/repair_factory.h"
#include "world.h"

typedef struct Hammer {
  HITBOX_ENTITY_HDR;  // 0x00
  s8 swingSpeed;      // 0xB4, swingPhase に毎フレーム足す量
  s8 rodHit;          // 0xB5, ゼロのリコイルロッドで叩かれた
  u8 unk_b6[2];       // 0xB6
  u8 unk_b8;          // 0xB8
  u8 unk_b9[3];       // 0xB9
  s32 chainLength;    // 0xBC, 吊っている天井からの長さ
  s16 swingPhase;     // 0xC0, 揺れの位相 (下位 8 ビットが SIN の添字)
  s16 swingSin;       // 0xC2, SIN(swingPhase)
} Hammer;
static_assert(sizeof(Hammer) == sizeof(Enemy));

typedef bool32 (*HammerBoolFunc)(Hammer*);
typedef void (*HammerFunc)(Hammer*);

// Hammer in Repair Factory

Entity* CreateBallChain(Coords32*, Entity*, u8);
Entity* CreateHammerRubble(Coords32*, u8);
static bool32 Hammer_SpawnRubble(Hammer*, u8);

static const HitboxDef sHammerHitboxDefs[5];
static void Hammer_OnHit(HitboxBody*, Coords32*, Coords32*);

static void Hammer_Init(Hammer*);
static void Hammer_Update(Hammer*);
static void Hammer_Die(Hammer*);

const EnemyRoutine gHammerRoutine = {
    [ENTITY_INIT] = (void*)Hammer_Init,
    [ENTITY_UPDATE] = (void*)Hammer_Update,
    [ENTITY_DIE] = (void*)Hammer_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Hammer* unused_080752cc(Coords32* c, u8 n) {
  Hammer* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HAMMER);
    p->pos = *c;
    p->work[0] = n, p->work[1] = 0;
  }
  return p;
}

static Hammer* FUN_0807532c(Entity* e, u8 n) {
  Hammer* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HAMMER);
    p->owner = e;
    p->work[0] = n, p->work[1] = 1;
  }
  return p;
}

static void Hammer_Init(Hammer* p) {
  Coords32 c;
  if (p->work[1] == 1) {
    EnableSpriteAnimation_Affine(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sHammerHitboxDefs[1], 1, Hammer_OnHit);
  }
  if (p->work[1] == 1) {
    p->pos = p->owner->pos;
    p->unk_b8 = 0;
    VELOCITY(p)->y = 0;
    p->swingPhase = 0;
    p->swingSin = 0;
    p->swingSpeed = 2;
    VELOCITY(p)->x = 0x1A00;
    p->rodHit = FALSE;
    p->pos.x -= PIXEL(8);
    p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y) + PIXEL(76);
    UNK_COORD(p)->x = p->pos.x;
    UNK_COORD(p)->y = Collision_FindCeilingY(p->pos.x, p->pos.y);
    p->chainLength = p->pos.y - UNK_COORD(p)->y;
    c = p->pos;
    c.y -= PIXEL(16);
    CreateBallChain(&c, (Entity*)p, 0);
  }
  if (p->work[1] == 1) {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    FUN_0807532c((Entity*)p, p->work[0]);
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  Hammer_Update(p);
}

static bool32 FUN_080755e8(Hammer*);
static bool32 FUN_08075628(Hammer*);
static bool32 FUN_080756e8(Hammer*);
static bool32 FUN_080755f0(Hammer*);

static void Hammer_Mode0(Hammer*);
static void Hammer_Mode1(Hammer*);
static void Hammer_Mode2(Hammer*);
static void Hammer_Mode3(Hammer*);
static bool8 Hammer_CheckRodHit(Hammer*);

static void Hammer_Update(Hammer* p) {
  static const HammerBoolFunc sHammerUpdates1[4] = {
      FUN_080755e8,
      FUN_08075628,
      FUN_080756e8,
      FUN_080755f0,
  };
  static const HammerFunc sHammerUpdates2[4] = {
      Hammer_Mode0,
      Hammer_Mode1,
      Hammer_Mode2,
      Hammer_Mode3,
  };

  if (p->work[1] == 1) {
    if ((p->owner)->mode[0] == ENTITY_EXIT) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      return;
    }
    if ((p->body).status & BODY_STATUS_DEAD) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      Hammer_Die(p);
      return;
    }
    Hammer_CheckRodHit(p);
  }
  (sHammerUpdates1[p->mode[1]])(p);
  (sHammerUpdates2[p->mode[1]])(p);
}

static void Hammer_Die(Hammer* p) {
  if (p->work[1] == 1) {
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }

    switch (p->mode[2]) {
      case 0: {
        p->mode[2] = 1;
        EXIT_BODY(p);
        FALLTHROUGH;
      }
      case 1: {
        p->mode[2]++;
        return;
      }

      case 2: {
        break;
      }

      default: {
        return;
      }
    }
  }

  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static bool32 FUN_080755e8(Hammer* p) { return TRUE; }

static void Hammer_Mode0(Hammer* p) {
  // nop
  return;
}

static bool32 FUN_080755f0(Hammer* p) { return TRUE; }

static void Hammer_Mode3(Hammer* p) {
  if (p->mode[2] == 0) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    p->mode[2]++;
  }
}

static bool32 FUN_08075628(Hammer* p) { return TRUE; }

static const HitboxDef sHammerHitboxDefs[5] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(22)},
     },
};  // 0x08367044

// 天井から鎖で吊られて揺れる, 振れ幅を 0x1A00 へ寄せながら位相を進めて振れ角と位置と絵の傾きを決める
// 残差: レジスタの割り当てだけ (原典は p が r4, 振れ角の sin / cos が r5 / r6, ldrsh の 0 は毎回 movs), こちらは 0 を 1 本のレジスタで共有する, Tier A-C 試済 (SIN をローカルに, 変数を分ける, 宣言位置, s16 / s32, 足し算の順)
NON_MATCH static void Hammer_Mode1(Hammer* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM041_HAMMER, 0));
      Hitbox_SetDefs(&p->body, &sHammerHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 swing, sin, cos;
      VELOCITY(p)->x += Q8_MUL_FLOOR(0x1A00 - VELOCITY(p)->x, Q8(0.016));
      p->swingPhase += p->swingSpeed;
      swing = SIN(p->swingPhase);
      p->swingSin = swing;
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->x >> 8, swing);
      sin = SIN(VELOCITY(p)->y);
      cos = COS(VELOCITY(p)->y);
      p->pos.x = Q8_MUL_FLOOR(p->chainLength, sin) + UNK_COORD(p)->x;
      p->pos.y = Q8_MUL_FLOOR(p->chainLength, cos) + UNK_COORD(p)->y;
      p->angle = -VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/Hammer_Mode1.inc");
#endif
}

static bool32 FUN_080756e8(Hammer* p) { return TRUE; }

// ロッドで叩かれて大きく振られ, 振り切ったところのブロックを壊し, 揺れが収まると (240 フレーム) 元の揺れ (モード 1) に戻る
// 残差: 原典は 365 命令でこちらは 317, case 1 / 2 / 6 で座標と sin / cos をスタック上の 8 バイト (アドレスを取られた値) に置き, case 1 と 5 が合流しない, こちらは値がレジスタに載って case 1 と 5 が合流する, Tier A 一部試済 (Coords32, s32[2])
NON_MATCH static void Hammer_Mode2(Hammer* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sHammerHitboxDefs[3]);
      if (p->pos.x > pZero2->pos.x) {
        if (p->swingSin > SIN(p->swingSpeed + p->swingPhase)) p->swingSpeed = -p->swingSpeed;
        VELOCITY(p)->x = 0x40;
        p->swingPhase = 0x40;
        p->swingSpeed = 2;
        p->mode[2] = 1;
      } else {
        if (p->swingSin > SIN(p->swingSpeed + p->swingPhase)) p->swingSpeed = -p->swingSpeed;
        VELOCITY(p)->x = -0x40;
        p->swingPhase = 0xC0;
        p->swingSpeed = 2;
        p->mode[2] = 5;
      }
      p->work[2] = 240;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 c;
      if (VELOCITY(p)->y < VELOCITY(p)->x) {
        VELOCITY(p)->y += 3;
        if (VELOCITY(p)->y >= VELOCITY(p)->x) {
          c.x = p->pos.x;
          c.y = p->pos.y - PIXEL(8);
          if (RepairFactory_BreakBlock(c.x, c.y) == TRUE) {
            Hammer_SpawnRubble(p, 0);
            PlaySound(SE_ENEMY_BOMB);
          }
          VELOCITY(p)->x = 0x4000;
          p->mode[2]++;
        }
      } else {
        VELOCITY(p)->y -= 3;
        if (VELOCITY(p)->y <= VELOCITY(p)->x) {
          c.x = p->pos.x;
          c.y = p->pos.y - PIXEL(8);
          if (RepairFactory_BreakBlock(c.x, c.y) == TRUE) {
            Hammer_SpawnRubble(p, 0);
            PlaySound(SE_ENEMY_BOMB);
          }
          VELOCITY(p)->x = 0x4000;
          p->mode[2]++;
        }
      }
      c.x = SIN(VELOCITY(p)->y);
      c.y = COS(VELOCITY(p)->y);
      p->pos.x = Q8_MUL_FLOOR(p->chainLength, c.x) + UNK_COORD(p)->x;
      p->pos.y = Q8_MUL_FLOOR(p->chainLength, c.y) + UNK_COORD(p)->y;
      p->angle = -VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Coords32 c;
      s32 swing;
      p->swingPhase += p->swingSpeed;
      swing = SIN(p->swingPhase);
      p->swingSin = swing;
      VELOCITY(p)->x += Q8_MUL_FLOOR(0x3800 - VELOCITY(p)->x, Q8(0.032));
      VELOCITY(p)->y = (swing * VELOCITY(p)->x) >> 16;
      c.x = SIN(VELOCITY(p)->y);
      c.y = COS(VELOCITY(p)->y);
      p->pos.x = Q8_MUL_FLOOR(p->chainLength, c.x) + UNK_COORD(p)->x;
      p->pos.y = Q8_MUL_FLOOR(p->chainLength, c.y) + UNK_COORD(p)->y;
      p->angle = -VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
    case 5: {
      s32 sin, cos;
      if (VELOCITY(p)->y < VELOCITY(p)->x) {
        VELOCITY(p)->y += 3;
        if (VELOCITY(p)->y >= VELOCITY(p)->x) {
          if (RepairFactory_BreakBlock(p->pos.x, p->pos.y - PIXEL(8)) == TRUE) {
            Hammer_SpawnRubble(p, 0);
            PlaySound(SE_ENEMY_BOMB);
          }
          VELOCITY(p)->x = 0x4000;
          p->mode[2]++;
        }
      } else {
        VELOCITY(p)->y -= 3;
        if (VELOCITY(p)->y <= VELOCITY(p)->x) {
          if (RepairFactory_BreakBlock(p->pos.x, p->pos.y - PIXEL(8)) == TRUE) {
            Hammer_SpawnRubble(p, 0);
            PlaySound(SE_ENEMY_BOMB);
          }
          VELOCITY(p)->x = 0x4000;
          p->mode[2]++;
        }
      }
      sin = SIN(VELOCITY(p)->y);
      cos = COS(VELOCITY(p)->y);
      p->pos.x = Q8_MUL_FLOOR(p->chainLength, sin) + UNK_COORD(p)->x;
      p->pos.y = Q8_MUL_FLOOR(p->chainLength, cos) + UNK_COORD(p)->y;
      p->angle = -VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      Coords32 c;
      s32 swing;
      p->swingPhase += p->swingSpeed;
      swing = SIN(p->swingPhase);
      p->swingSin = swing;
      VELOCITY(p)->x += Q8_MUL_FLOOR(0x3800 - VELOCITY(p)->x, Q8(0.032));
      VELOCITY(p)->y = (swing * VELOCITY(p)->x) >> 16;
      c.x = SIN(VELOCITY(p)->y);
      c.y = COS(VELOCITY(p)->y);
      p->pos.x = Q8_MUL_FLOOR(p->chainLength, c.x) + UNK_COORD(p)->x;
      p->pos.y = Q8_MUL_FLOOR(p->chainLength, c.y) + UNK_COORD(p)->y;
      p->angle = -VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
#else
  INCFUNC("asm/func/Hammer_Mode2.inc");
#endif
}

// ロッドで叩かれて当たったら, 振られる (モード 2) へ
static bool8 Hammer_CheckRodHit(Hammer* p) {
  if (((p->body).status & BODY_STATUS_HIT_NO_DAMAGE) && p->rodHit == TRUE) {
    p->mode[1] = 2, p->mode[2] = 0;
    p->rodHit = FALSE;
  }
  return TRUE;
}

// ゼロのリコイルロッドで叩かれたら印を付ける
static void Hammer_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if (def->role == ROLE_PLAYER && (def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    ((Hammer*)body->owner)->rodHit = TRUE;
  }
}

static bool32 Hammer_SpawnRubble(Hammer* p, u8 _) {
  Coords32 c;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateHammerRubble(&c, 0);
  return TRUE;
}
