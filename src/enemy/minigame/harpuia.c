#include "enemy.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "gba/syscall.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "vfx/battle.h"

// ミニゲームでハルピュイアが乗るアステファルコンと, メルネットたたき (ゼロ) ととりでキルキル (ハルピュイア) のメルネット

// work[0]
enum HarpuiaMinigameEnemyKind {
  HPMG_AZTEC_FALCON,        // ハルピュイアが乗るアステファルコンの胴体
  HPMG_AZTEC_FALCON_BLADE,  // アステファルコンの背中の刃, 胴体より手前に出す
  HPMG_ZERO_MELLNET,        // メルネットたたき (ゼロのミニゲーム) のメルネット
  HPMG_HARPUIA_MELLNET,     // とりでキルキル (ハルピュイアのミニゲーム) のメルネット
};

typedef struct HarpuiaMinigameEnemy {
  HITBOX_ENTITY_HDR;  // 0x00
  bool8 big;          // 0xB4, 大きいメルネット, 硬くて倒すと 5 点, ロッドで突くと吹き飛ぶ
  bool8 flung;        // 0xB5, ロッドで突かれて吹き飛んでいる最中か
  u8 chainBonus;      // 0xB6, 吹き飛んだメルネットに当たったか, 1 なら 1 体目, 2 なら 2 体目以降で, 倒したときの得点がその 2 倍になる
  u8 hitCount;        // 0xB7, 吹き飛んでいる間に当たったメルネットの数 (1 で止まる)
  u8 unk_b8[12];      // 0xB8
} HarpuiaMinigameEnemy;
static_assert(sizeof(HarpuiaMinigameEnemy) == sizeof(Enemy));

Entity* CreateMinigameMellnetDebris(Coords32*, u8, MotionID, u32);

typedef void (*HarpuiaMinigameEnemyFunc)(HarpuiaMinigameEnemy*);
typedef bool32 (*HarpuiaMinigameEnemyBoolFunc)(HarpuiaMinigameEnemy*);

static void HarpuiaMinigameEnemy_Init(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Update(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Die(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

const EnemyRoutine gHarpuiaMinigameEnemyRoutine = {
    [ENTITY_INIT] = (void*)HarpuiaMinigameEnemy_Init,
    [ENTITY_UPDATE] = (void*)HarpuiaMinigameEnemy_Update,
    [ENTITY_DIE] = (void*)HarpuiaMinigameEnemy_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static bool32 true_0809b350(HarpuiaMinigameEnemy* p);
static bool32 true_0809b408(HarpuiaMinigameEnemy* p);
static bool32 true_0809b410(HarpuiaMinigameEnemy* p);
static bool32 true_0809b418(HarpuiaMinigameEnemy* p);
static bool32 true_0809b4d8(HarpuiaMinigameEnemy* p);
static bool32 true_0809b950(HarpuiaMinigameEnemy* p);

static const HarpuiaMinigameEnemyBoolFunc sHarpuiaMinigameEnemyUpdates1[6] = {
    true_0809b350,
    true_0809b408,
    true_0809b410,
    true_0809b418,
    true_0809b4d8,
    true_0809b950,
};

static void HarpuiaMinigameEnemy_Mode0(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Mode1(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Mode2(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Mode3(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Mode4(HarpuiaMinigameEnemy* p);
static void HarpuiaMinigameEnemy_Mode5(HarpuiaMinigameEnemy* p);

static const HarpuiaMinigameEnemyFunc sHarpuiaMinigameEnemyUpdates2[6] = {
    HarpuiaMinigameEnemy_Mode0,
    HarpuiaMinigameEnemy_Mode1,
    HarpuiaMinigameEnemy_Mode2,
    HarpuiaMinigameEnemy_Mode3,
    HarpuiaMinigameEnemy_Mode4,
    HarpuiaMinigameEnemy_Mode5,
};

static const HitboxDef sHarpuiaMinigameEnemyHitboxDefs[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 8,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
};

HarpuiaMinigameEnemy* CreateHarpuiaMinigameAztecFalcon(Entity* harpuia, Coords32* c, u8 n) {
  HarpuiaMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HARPUIA_MG);
    p->pos = *c;
    p->work[0] = HPMG_AZTEC_FALCON;
    p->work[1] = n;
    p->owner = harpuia;
  }
  return p;
}

HarpuiaMinigameEnemy* CreateHarpuiaMinigameAztecFalconBlade(HarpuiaMinigameEnemy* falcon, Coords32* c, u8 n) {
  HarpuiaMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HARPUIA_MG);
    p->pos = *c;
    p->work[0] = HPMG_AZTEC_FALCON_BLADE;
    p->work[1] = n;
    p->owner = (Entity*)falcon;
  }
  return p;
}

HarpuiaMinigameEnemy* CreateZeroMinigameMellnet(ZeroMinigameState* s, Coords32* c, u8 n, bool8 big) {
  HarpuiaMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HARPUIA_MG);
    p->pos = *c;
    p->work[0] = HPMG_ZERO_MELLNET;
    p->work[1] = n;
    p->big = big;
    p->owner = (Entity*)s;
  }
  return p;
}

HarpuiaMinigameEnemy* CreateHarpuiaMinigameMellnet(HarpuiaMinigameState* s, Coords32* c, u8 n, bool8 big) {
  HarpuiaMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HARPUIA_MG);
    p->pos = *c;
    p->work[0] = HPMG_HARPUIA_MELLNET;
    p->work[1] = n;
    p->big = big;
    p->owner = (Entity*)s;
  }
  return p;
}

// 残差はゼロのメルネットの分岐の末尾で mode[1] の 4 と mode[2..3] の 0 のレジスタ (r0/r1) が入れ替わるだけ, 原典は 4 を routine の 2 回目の ldr より前に作る (routine の添字 4 を入れたレジスタを mode[1] に流用している形)
// 試済: 文の分割, mode[2] = mode[3] = 0, mode[1] = work[0] + 2, inline の routine setter (routine のみ, routine と mode の両方), onHit の直接代入
NON_MATCH static void HarpuiaMinigameEnemy_Init(HarpuiaMinigameEnemy* p) {
#ifdef NONMATCHING_C
  if (p->work[0] == HPMG_AZTEC_FALCON) {
    Coords32 c;
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    SetSpriteTableChara(p);
    p->renderPrio = 17;
    SET_FACING(p, TRUE);
    c = p->pos;
    p->link = (Entity*)CreateHarpuiaMinigameAztecFalconBlade(p, &c, 0);
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = p->owner->uniqueID;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == HPMG_AZTEC_FALCON_BLADE) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    SetSpriteTableChara(p);
    p->renderPrio = 15;
    SET_FACING(p, TRUE);
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = p->owner->owner->uniqueID;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == HPMG_ZERO_MELLNET) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    if (p->big == TRUE) {
      INIT_BODY(p, &sHarpuiaMinigameEnemyHitboxDefs[0], 24, NULL);
      p->palID = 2;
    } else {
      INIT_BODY(p, &sHarpuiaMinigameEnemyHitboxDefs[0], 8, NULL);
      p->palID = 1;
    }
    HitboxBody_SetOnHit(HarpuiaMinigameEnemy_OnHit, &p->body);
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 4, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sHarpuiaMinigameEnemyHitboxDefs[3], 4, NULL);
    p->palID = 0;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 5, p->mode[2] = 0, p->mode[3] = 0;
  }
  HarpuiaMinigameEnemy_Update(p);
#else
  INCFUNC("asm/func/HarpuiaMinigameEnemy_Init.inc");
#endif
}

static void HarpuiaMinigameEnemy_Update(HarpuiaMinigameEnemy* p) {
  (sHarpuiaMinigameEnemyUpdates1[p->mode[1]])(p);
  (sHarpuiaMinigameEnemyUpdates2[p->mode[1]])(p);
}

static void HarpuiaMinigameEnemy_Die(HarpuiaMinigameEnemy* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
}

static bool32 true_0809b350(HarpuiaMinigameEnemy* _) { return TRUE; }

// アステファルコンの胴体, ハルピュイアに付いていき, ハルピュイアの mg.harpuia.airborne に合わせてアニメーションを切り替える
static void HarpuiaMinigameEnemy_Mode0(HarpuiaMinigameEnemy* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM191_AZTEC_FALCON, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Entity* harpuia = p->owner;
      p->pos.x = harpuia->pos.x, p->pos.y = harpuia->pos.y;
      UpdateSpriteAnimation(p);
      if ((((Player*)p->owner)->mg).harpuia.airborne == 1) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM191_AZTEC_FALCON, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      Entity* harpuia = p->owner;
      p->pos.x = harpuia->pos.x, p->pos.y = harpuia->pos.y;
      UpdateSpriteAnimation(p);
      if ((((Player*)p->owner)->mg).harpuia.airborne == 0) {
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 true_0809b408(HarpuiaMinigameEnemy* _) { return TRUE; }

static void HarpuiaMinigameEnemy_Mode1(HarpuiaMinigameEnemy* _) {}

static bool32 true_0809b410(HarpuiaMinigameEnemy* _) { return TRUE; }

static void HarpuiaMinigameEnemy_Mode2(HarpuiaMinigameEnemy* _) {}

static bool32 true_0809b418(HarpuiaMinigameEnemy* _) { return TRUE; }

// アステファルコンの背中の刃, 胴体に付いていき, 胴体と同じくハルピュイアの mg.harpuia.airborne に合わせてアニメーションを切り替える
static void HarpuiaMinigameEnemy_Mode3(HarpuiaMinigameEnemy* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM191_AZTEC_FALCON, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Entity* falcon = p->owner;
      p->pos.x = falcon->pos.x, p->pos.y = falcon->pos.y;
      UpdateSpriteAnimation(p);
      if ((((Player*)p->owner->owner)->mg).harpuia.airborne == 1) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM191_AZTEC_FALCON, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      Entity* falcon = p->owner;
      p->pos.x = falcon->pos.x, p->pos.y = falcon->pos.y;
      UpdateSpriteAnimation(p);
      if ((((Player*)p->owner->owner)->mg).harpuia.airborne == 0) {
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 true_0809b4d8(HarpuiaMinigameEnemy* _) { return TRUE; }

// メルネットたたきのメルネット, unk_coord の位置へ寄ってから少し待ち, ゼロへ向かって飛んで消える, 大きいものはロッドで突くと吹き飛んでほかのメルネットに当たる
static void HarpuiaMinigameEnemy_Mode4(HarpuiaMinigameEnemy* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    Coords32 c;
    u32 n;
    if (p->chainBonus != 0) {
      ZeroMinigameState* s = (ZeroMinigameState*)p->owner;
      if (s->phase != 2) {
        s->score += p->chainBonus * 2;
        PlaySound(SE_MINIGAME_SCORE);
      }
    } else if (p->big == TRUE) {
      ZeroMinigameState* s = (ZeroMinigameState*)p->owner;
      if (s->phase != 2) {
        s->score += 5;
        PlaySound(SE_MINIGAME_SCORE);
      }
    } else {
      ZeroMinigameState* s = (ZeroMinigameState*)p->owner;
      if (s->phase != 2) {
        s->score++;
        PlaySound(SE_MINIGAME_SCORE);
      }
    }
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateMinigameMellnetDebris(&c, p->big + 1, MOTION(OM071_MELLNET, 7), n);
    CreateMinigameMellnetDebris(&c, p->big + 1, MOTION(OM071_MELLNET, 8), n);
    CreateMinigameMellnetDebris(&c, p->big + 1, MOTION(OM071_MELLNET, 9), n);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    return;
  }
  // ロッドで突かれたら吹き飛ぶ
  if (!p->flung && ((p->body).status & BODY_STATUS_WHITE) && p->link != NULL) {
    p->flung = TRUE;
    p->mode[2] = 10;
  }
  switch (p->mode[2]) {
    case 0: {
      p->link = NULL;
      p->flung = FALSE;
      p->chainBonus = 0;
      p->hitCount = 0;
      SetSpriteAnimation(p, MOTION(OM071_MELLNET, 3));
      if (pZero2->pos.x > p->pos.x) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.094));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.094));
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[2] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.094));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.094));
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2] = 5;
      }
      break;
    }
    case 5: {
      s32 n;
      p->link = NULL;
      p->flung = FALSE;
      SetSpriteAnimation(p, MOTION(OM071_MELLNET, 3));
      // ゼロから自分への向き (長さ 0x100)
      UNK_COORD(p)->x = p->pos.x - pZero2->pos.x;
      UNK_COORD(p)->y = p->pos.y - (pZero2->pos.y - PIXEL(16));
      n = Sqrt(POW2(UNK_COORD(p)->x >> 2) + POW2(UNK_COORD(p)->y >> 2)) * 4;
      if (n != 0) {
        UNK_COORD(p)->x = (UNK_COORD(p)->x << 8) / n;
        UNK_COORD(p)->y = (UNK_COORD(p)->y << 8) / n;
      } else {
        // ゼロと重なっていたら, ゼロの向いている方から来たことにする
        if (!(pZero2->flags & X_FLIP)) {
          UNK_COORD(p)->x = -PIXEL(1);
        } else {
          UNK_COORD(p)->x = PIXEL(1);
        }
        UNK_COORD(p)->y = n;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(UNK_COORD(p)->x, -PIXEL(2.5));
      VELOCITY(p)->y = Q8_MUL_FLOOR(UNK_COORD(p)->y, -PIXEL(2.5));
      PlaySound(SE_UNK_108);
      p->work[2] = 180;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 10: {
      s32 n;
      // ゼロから自分への向きへ吹き飛ぶ
      UNK_COORD(p)->x = p->pos.x - pZero2->pos.x;
      UNK_COORD(p)->y = p->pos.y - (pZero2->pos.y - PIXEL(16));
      n = Sqrt(POW2(UNK_COORD(p)->x >> 2) + POW2(UNK_COORD(p)->y >> 2)) * 4;
      if (n != 0) {
        UNK_COORD(p)->x = (UNK_COORD(p)->x << 8) / n;
        UNK_COORD(p)->y = (UNK_COORD(p)->y << 8) / n;
      } else {
        if (!(pZero2->flags & X_FLIP)) {
          UNK_COORD(p)->x = -PIXEL(1);
        } else {
          UNK_COORD(p)->x = PIXEL(1);
        }
        UNK_COORD(p)->y = n;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(UNK_COORD(p)->x, PIXEL(7));
      VELOCITY(p)->y = Q8_MUL_FLOOR(UNK_COORD(p)->y, PIXEL(7));
      SetSpriteAnimation(p, MOTION(OM071_MELLNET, 3));
      Hitbox_SetDefs(&p->body, &sHarpuiaMinigameEnemyHitboxDefs[2]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.094));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.094));
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        ZeroMinigameState* s = (ZeroMinigameState*)p->owner;
        if (s->phase != 2) {
          s->score += 5;
          PlaySound(SE_MINIGAME_SCORE);
        }
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static bool32 true_0809b950(HarpuiaMinigameEnemy* _) { return TRUE; }

// とりでキルキルのメルネット, 出てきた場所のまわりを少しうろついてから, ハルピュイアへ向かって飛んで消える, 倒されると破片を出す
static void HarpuiaMinigameEnemy_Mode5(HarpuiaMinigameEnemy* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    Coords32 c;
    u32 n;
    Entity* e;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    e = CreateMinigameMellnetDebris(&c, 0, MOTION(OM071_MELLNET, 7), n);
    e->owner = p->owner;
    e = CreateMinigameMellnetDebris(&c, 0, MOTION(OM071_MELLNET, 8), n);
    e->owner = p->owner;
    e = CreateMinigameMellnetDebris(&c, 0, MOTION(OM071_MELLNET, 9), n);
    e->owner = p->owner;
    PlaySound(SE_ENEMY_EXPLODE);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    HarpuiaMinigameEnemy_Die(p);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM071_MELLNET, 3));
      (*UNK_COORD(p)) = p->pos;
      if (pZero2->pos.x > p->pos.x) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->work[2] = 11;
      p->work[3] = 4;
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->pos.x + PIXEL(JITTER(gRng, 40));
      // IDIOM(plus-minus-n)
      VELOCITY(p)->y = p->pos.y + PIXEL(JITTER(gRng, 40));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == TRUE) {
        p->pos.x -= PIXEL(960);
        UNK_COORD(p)->x -= PIXEL(960);
        VELOCITY(p)->x -= PIXEL(960);
      }
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = 11;
        if (p->work[3] == 0 || --p->work[3] == 0) {
          p->mode[2]++;
        } else {
          // IDIOM(plus-minus-n)
          VELOCITY(p)->x = UNK_COORD(p)->x + PIXEL(JITTER(gRng, 40));
          // IDIOM(plus-minus-n)
          VELOCITY(p)->y = UNK_COORD(p)->y + PIXEL(JITTER(gRng, 40));
        }
      } else {
        p->pos.x += Q8_MUL_FLOOR(VELOCITY(p)->x - p->pos.x, Q8(0.125));
        p->pos.y += Q8_MUL_FLOOR(VELOCITY(p)->y - p->pos.y, Q8(0.125));
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 7;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == TRUE) {
        p->pos.x -= PIXEL(960);
      }
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2] = 5;
      }
      break;
    }
    case 5: {
      s32 n;
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == TRUE) {
        p->pos.x -= PIXEL(960);
      }
      SetSpriteAnimation(p, MOTION(OM071_MELLNET, 3));
      // ハルピュイアから自分への向き (長さ 0x100)
      UNK_COORD(p)->x = p->pos.x - pZero2->pos.x;
      UNK_COORD(p)->y = p->pos.y - (pZero2->pos.y - PIXEL(54));
      n = Sqrt(POW2(UNK_COORD(p)->x >> 2) + POW2(UNK_COORD(p)->y >> 2)) * 4;
      if (n != 0) {
        UNK_COORD(p)->x = (UNK_COORD(p)->x << 8) / n;
        UNK_COORD(p)->y = (UNK_COORD(p)->y << 8) / n;
      } else {
        // ゼロと重なっていたら, ゼロの向いている方から来たことにする
        if (!(pZero2->flags & X_FLIP)) {
          UNK_COORD(p)->x = -PIXEL(1);
        } else {
          UNK_COORD(p)->x = PIXEL(1);
        }
        UNK_COORD(p)->y = n;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(UNK_COORD(p)->x, -PIXEL(2.75));
      VELOCITY(p)->y = Q8_MUL_FLOOR(UNK_COORD(p)->y, -PIXEL(2.75));
      UpdateSpriteAnimation(p);
      p->work[2] = 120;
      p->mode[2]++;
      break;
    }
    case 6: {
      if (((HarpuiaMinigameState*)p->owner)->scrollWrapped == TRUE) {
        p->pos.x -= PIXEL(960);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// ロッドで突かれた大きいメルネットは吹き飛ぶ準備をし, 吹き飛んだメルネットに当たったメルネットには得点のボーナスを付ける
static void HarpuiaMinigameEnemy_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  HarpuiaMinigameEnemy* p = (HarpuiaMinigameEnemy*)body->owner;
  if ((def->attr.hurtMask & (0xFF | (0xFF << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    if (p->big == TRUE) {
      p->link = (Entity*)(body->opponent)->owner;
    }
  } else {
    if (def->attr.atk.type == ATK_ROD) {
      return;
    }
    if (def->faction != FACTION_ALLY) {
      if (p->big == TRUE) {
        if ((p->body).hp <= 16) {
          (p->body).hp += 8;
        }
      } else {
        p->chainBonus = 1;
      }
    }
  }
  if (def->attr.atk.type != ATK_ROD && def->faction != FACTION_ALLY) {
    HarpuiaMinigameEnemy* q = (HarpuiaMinigameEnemy*)(body->opponent)->owner;
    if (q->big != TRUE && (body->hitDef)->faction == FACTION_NEUTRAL) {
      if (p->hitCount != 0) {
        q->chainBonus = 2;
      } else {
        p->hitCount++;
      }
    }
  }
}
