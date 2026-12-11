#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// x が lo 以上 hi 未満かを, 符号なしの 1 回の比較で調べる
// 幅は hi - lo のまま渡す (2 * 距離 の定数に書き直すと, 比べる値が 1 小さく正規化されて一致しない)
#define IN_RANGE(x, lo, hi) ((u32)((x) - (lo)) < (u32)((hi) - (lo)))

typedef struct Batring {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 initX;          // 0xB4
  u8 xflip;           // 0xB8, 向き (X_FLIP を立てるか)
  u8 unk_b9;          // 0xB9
  u8 hitSide;         // 0xBA, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左
  u8 unk_bb;          // 0xBB
  Entity* elfx;       // 0xBC, 属性攻撃を受けたときのエフェクト
  u8 elementHit;      // 0xC0, 受けた属性 (1: 電撃, 2: 氷), 0 なら受けていない
  u8 unk_c1[3];       // 0xC1
} Batring;
static_assert(sizeof(Batring) == sizeof(Enemy));

typedef bool32 (*BatringBoolFunc)(Batring*);
typedef void (*BatringFunc)(Batring*);

static bool8 Batring_ApplyElementHit(Batring*);

Entity* CreateBatringDebrisBody(Coords32*, u8);
Entity* CreateBatringDebrisParts(Coords32*, u8, MotionID, s32);

static const HitboxDef sBatringHitboxDefs[14];
static const Coords32 sBatringElementCoord;

static void Batring_OnHit(HitboxBody*, Coords32*, Coords32*);

static void Batring_Init(Batring*);
static void Batring_Update(Batring*);
static void Batring_Die(Batring*);

const EnemyRoutine gBatringRoutine = {
    [ENTITY_INIT] = (void*)Batring_Init,
    [ENTITY_UPDATE] = (void*)Batring_Update,
    [ENTITY_DIE] = (void*)Batring_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

// Unused
static Batring* CreateBatring(Coords32* c, u8 n) {
  Batring* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_BATRING);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Batring_Init(Batring* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  if (p->work[0] == 0) {
    p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y) + PIXEL(14);
    if (FLAG(gSystemSaveData.flags, MOD_BATRING) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, &sBatringHitboxDefs[0], 10, NULL);
    } else {
      INIT_BODY(p, &sBatringHitboxDefs[0], 6, NULL);
    }
  } else {
    if (FLAG(gSystemSaveData.flags, MOD_BATRING) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, &sBatringHitboxDefs[2], 10, NULL);
    } else {
      INIT_BODY(p, &sBatringHitboxDefs[2], 6, NULL);
    }
  }
  HitboxBody_SetOnHit(Batring_OnHit, &p->body);
  p->initX = p->pos.x;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->elfx = NULL;
  p->unk_b9 = 0;
  p->xflip = 0;
  p->unk_bb = 0;
  if (p->work[0] == 0) {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[1] = 0;
  if (IsFrozen(p)) {
    if (p->work[0] == 0) {
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 2));
    } else {
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 1));
    }
    UpdateSpriteAnimation(p);
  }
  p->elementHit = 0;
  p->hitSide = 0;
  Batring_Update(p);
}

static bool32 FUN_08067694(Batring*);
static bool32 FUN_080676ac(Batring*);
static bool32 FUN_080677dc(Batring*);
static bool32 FUN_08067a60(Batring*);
static bool32 FUN_08067c48(Batring*);
static bool32 FUN_08067f18(Batring*);
static bool32 FUN_08067f6c(Batring*);
static bool32 FUN_08067f74(Batring*);
static bool32 FUN_08068014(Batring*);

const BatringBoolFunc sBatringUpdates1[9] = {
    FUN_08067694,
    FUN_080676ac,
    FUN_080677dc,
    FUN_08067a60,
    FUN_08067c48,
    FUN_08067f18,
    FUN_08067f6c,
    FUN_08067f74,
    FUN_08068014,
};

static void Batring_Mode0(Batring*);
static void Batring_Mode1(Batring*);
static void Batring_Mode2(Batring*);
static void Batring_Mode3(Batring*);
static void Batring_Mode4(Batring*);
static void Batring_Mode5(Batring*);
static void Batring_Mode6(Batring*);
static void Batring_Mode7(Batring*);
static void Batring_Mode8(Batring*);

const BatringFunc sBatringUpdates2[9] = {
    Batring_Mode0,
    Batring_Mode1,
    Batring_Mode2,
    Batring_Mode3,
    Batring_Mode4,
    Batring_Mode5,
    Batring_Mode6,
    Batring_Mode7,
    Batring_Mode8,
};

static void Batring_Update(Batring* p) {
  if (((p->body).status & BODY_STATUS_DEAD) && (p->mode[1] != 8 || IsFrozen((Entity*)p))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Batring_Die(p);
    return;
  }
  // ゼロから左右 280 ドットより離れたら消える
  if ((pZero2->pos.x - p->pos.x > 0) ? (pZero2->pos.x - p->pos.x > PIXEL(280)) : (p->pos.x - pZero2->pos.x > PIXEL(280))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->work[1] = 1;
    Batring_Die(p);
    return;
  }
  sBatringUpdates1[p->mode[1]](p);
  Batring_ApplyElementHit(p);
  if (p->mode[1] == 8 || p->mode[1] == 5 || p->mode[1] == 7 || !IsFrozen((Entity*)p)) {
    sBatringUpdates2[p->mode[1]](p);
  }
}

// 倒されたとき, 斬られていれば床まで落ちてから, そうでなければその場で, 煙と破片を出して消える
static void Batring_Die(Batring* p) {
  Coords32 c;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 6));
      if ((p->body).status & BODY_STATUS_DEAD) {
        if ((p->body).status & BODY_STATUS_SLASHED) {
          p->mode[2] = 1;
        } else {
          p->mode[2] = 10;
        }
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (p->xflip == 0) {
        c.x -= PIXEL(8);
        c.y += PIXEL(8);
      } else {
        c.x += PIXEL(8);
        c.y += PIXEL(8);
      }
      if (p->hitSide == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->hitSide == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      if (p->work[1] == 0) TryDropItem(1, &p->pos);
      p->work[2] = 1;
      p->mode[2]++;
      break;
    }
    case 3: {
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] != 0 && --p->work[2] != 0 && Collision_GetAttrAt(p->pos.x, p->pos.y) == 0) return;
      CreateBatringDebrisBody(&p->pos, p->xflip);
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 6));
      UpdateSpriteAnimation(p);
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      p->work[3]++;
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          u32 n = RANDOM(gRng) & 3;
          Coords32 c2;
          c2.x = p->pos.x;
          c2.y = p->pos.y;
          CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 8), n);
          CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 9), n);
          CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 10), n);
        }
        PlaySound(SE_ENEMY_EXPLODE);
        if (p->work[1] == 0) {
          if (gScore.enemyCount < 9999) gScore.enemyCount++;
          DropEnemyDisk(p, &p->pos);
        }
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        return;
      }
      if (p->work[2] == 0 || --p->work[2] != 0) return;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 8), n);
        CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 9), n);
        CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 10), n);
      }
      PlaySound(SE_ENEMY_EXPLODE);
      if (p->work[1] == 0) {
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
      }
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (p->work[1] == 0) {
        TryDropItem(1, &p->pos);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        {
          u32 n = RANDOM(gRng) & 3;
          Coords32 c2;
          c2.x = p->pos.x;
          c2.y = p->pos.y;
          CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 8), n);
          CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 9), n);
          CreateBatringDebrisParts(&c2, p->xflip, MOTION(OM006_BATRING, 10), n);
        }
        if (p->work[1] == 0) {
          if (gScore.enemyCount < 9999) gScore.enemyCount++;
          DropEnemyDisk(p, &p->pos);
        }
      }
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
  }
}

static bool32 FUN_08067694(Batring* p) { return TRUE; }

static void Batring_Mode0(Batring* p) {
  if (p->mode[2] == 0) {
    p->mode[2] = 1;
  }
}

static bool32 FUN_080676ac(Batring* p) { return TRUE; }

// 待機しながらゼロを待ち, 左右 80 ドット以内で自分より下に来たら 3/4 の確率でモード 3, 残りはモード 2 へ
static void Batring_Mode1(Batring* p) {
  switch (p->mode[2]) {
    case 0: {
      GotoSpriteAnimation(p, MOTION(OM006_BATRING, 1), 2, 0);
      if (p->xflip == 0) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UpdateSpriteAnimation(p);
      p->unk_b9 = 0;
      Hitbox_SetDefs(&p->body, sBatringHitboxDefs);
      p->unk_bb = 0;
      p->work[2] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      if (IN_RANGE(pZero2->pos.x, p->pos.x - PIXEL(80), p->pos.x + PIXEL(80))) {
        if (p->pos.y < pZero2->pos.y) {
          if (RANDOM(gRng) % 16 < 12) {
            p->mode[1] = 3, p->mode[2] = 4, p->mode[3] = 0;
          } else {
            p->mode[1] = 2, p->mode[2] = 0;
          }
        } else {
          p->work[2] = 30;
          p->mode[2] = 1;
        }
      }
      break;
    }
  }
}

static bool32 FUN_080677dc(Batring* p) { return TRUE; }

static const HitboxDef sBatringHitboxDefs[14] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(28), PIXEL(19)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(21)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(33), PIXEL(19)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(35), PIXEL(21)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(20)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(22)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_NEUTRAL,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [13] = {
           kind : HITBOX_HURT,
           faction : FACTION_NEUTRAL,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
           },
};

static const Coords32 sBatringElementCoord = {PIXEL(0), PIXEL(0)};

// 飛び上がってゼロを追いかけ, 左右 80 ドット以内でゼロより上にいて周りが空いていれば, 確率でモード 3 (落ちて跳ねる) へ
static void Batring_Mode2(Batring* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 0));
      p->unk_b9 = 1;
      Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[2]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 12;
      p->unk_bb = 0;
      VELOCITY(p)->y = -PIXEL(2.5);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s8 cmdIdx;
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y > 0) p->mode[2]++;
      cmdIdx = (p->motion).cmdIdx;
      if (cmdIdx == 1 || cmdIdx == 2 || cmdIdx == 3) {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[4]);
      } else {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[2]);
      }
      if ((p->pos.y - pZero2->pos.y > 0) ? (p->pos.y - pZero2->pos.y > PIXEL(160)) : (pZero2->pos.y - p->pos.y > PIXEL(160))) {
        p->mode[2] = 1;
      }
      break;
    }
    case 2: {
      p->work[2] = 1;
      p->work[3] = 96;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 x, y;
      s8 cmdIdx;
      UpdateSpriteAnimation(p);
      cmdIdx = (p->motion).cmdIdx;
      if (cmdIdx == 1 || cmdIdx == 2 || cmdIdx == 3) {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[4]);
      } else {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[2]);
      }
      if (p->work[2] != 0 && --p->work[2] == 0) {
        Coords32 v;
        s32 y;
        v.x = pZero2->pos.x - p->pos.x;
        y = p->pos.y + PIXEL(24);
        v.y = pZero2->pos.y - y;
        if ((v.x != 0) || (v.y != 0)) {
          u16 len = Sqrt(v.x * v.x + v.y * v.y);
          v.x = (v.x << 8) / len;
          v.y = (v.y << 8) / len;
        } else {
          v.x = PIXEL(1);
        }
        VELOCITY(p)->x = Q8_MUL_FLOOR(v.x, PIXEL(0.5));
        VELOCITY(p)->y = Q8_MUL_FLOOR(v.y, PIXEL(0.5));
        p->work[2] = 16;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      x = p->pos.x;
      y = p->pos.y;
      if (IN_RANGE(pZero2->pos.x, x - PIXEL(80), x + PIXEL(80))) {
        if (p->work[3] != 0 && --p->work[3] == 0) {
          if (RANDOM(gRng) % 16 < 8 && y <= pZero2->pos.y) {
            TileAttr attr = Collision_GetAttrAt(x, y);
            attr |= Collision_GetAttrAt(x + PIXEL(18), y + PIXEL(18));
            attr |= Collision_GetAttrAt(x - PIXEL(18), y + PIXEL(18));
            attr |= Collision_GetAttrAt(x + PIXEL(18), y - PIXEL(18));
            attr |= Collision_GetAttrAt(x - PIXEL(18), y - PIXEL(18));
            if (attr == 0) {
              p->mode[1] = 3, p->mode[2] = 0;
            }
          }
          p->work[3] = 96;
        }
      } else {
        p->work[3] = 96;
      }
      break;
    }
  }
}

static bool32 FUN_08067a60(Batring* p) { return TRUE; }

// 少し待ってから床まで落ち, ゼロのいる側を向いて跳ね, また床に着いたらモード 4 へ
static void Batring_Mode3(Batring* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] & 1) UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM006_BATRING, 1));
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2]++ & 1) UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      p->unk_b9 = 0;
      Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[6]);
      p->unk_bb = 1;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      s32 y, dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      UpdateSpriteAnimation(p);
      y = p->pos.y + VELOCITY(p)->y + PIXEL(14);
      dy = Collision_PushOutUp(p->pos.x, y);
      if (dy != 0) {
        VELOCITY(p)->y = 0;
        p->pos.y += dy;
        p->mode[2]++;
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
    case 6: {
      PlaySound(SE_UNK_104);
      if (pZero2->pos.x < p->pos.x) {
        SetSpriteAnimation(p, MOTION(OM006_BATRING, 3));
      } else {
        SetSpriteAnimation(p, MOTION(OM006_BATRING, 5));
      }
      VELOCITY(p)->y = -PIXEL(1.5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      s32 dy;
      s8 cmdIdx;
      UpdateSpriteAnimation(p);
      cmdIdx = (p->motion).cmdIdx;
      if ((cmdIdx == 2 || cmdIdx == 3 || cmdIdx == 4) || (cmdIdx == 8 || cmdIdx == 9 || cmdIdx == 10)) {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[10]);
      } else {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[8]);
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(14));
      if (dy != 0) {
        p->pos.y += dy;
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 FUN_08067c48(Batring* p) { return TRUE; }

// 床を這ってゼロの方へ進み, 壁に当たるか時間切れで少し浮き上がって, ゼロから遠ければ消え, 近ければモード 2 へ
static void Batring_Mode4(Batring* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->unk_b9 = 0;
      Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[8]);
      p->work[2] = 4;
      p->unk_bb = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      if (pZero2->pos.x < p->pos.x) {
        VELOCITY(p)->x = -PIXEL(2);
        SetSpriteAnimation(p, MOTION(OM006_BATRING, 3));
      } else {
        VELOCITY(p)->x = PIXEL(2);
        SetSpriteAnimation(p, MOTION(OM006_BATRING, 5));
      }
      p->work[2] = 255;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      bool8 done = FALSE;
      s8 cmdIdx;
      TileAttr attr;
      s32 x, y = p->pos.y;
      if (VELOCITY(p)->x < 0) {
        x = p->pos.x + VELOCITY(p)->x - PIXEL(14);
      } else {
        x = p->pos.x + VELOCITY(p)->x + PIXEL(14);
      }
      attr = Collision_GetAttrAt(x, y);
      if ((attr & 0xF) == SHAPE_BLOCK) {
        done = TRUE;
      } else {
        u32 floorY;
        s32 height;
        p->pos.x += VELOCITY(p)->x;
        floorY = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(8)) - PIXEL(14);
        height = floorY - p->pos.y;
        if (height > PIXEL(7)) {
          VELOCITY(p)->y += PIXEL(0.25);
          if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
          p->pos.y += VELOCITY(p)->y;
          if (p->pos.y > floorY) p->pos.y = floorY;
          if (VELOCITY(p)->x < 0) {
            VELOCITY(p)->x = -PIXEL(1);
          } else {
            VELOCITY(p)->x = PIXEL(1);
          }
        } else {
          VELOCITY(p)->y = 0;
          p->pos.y = floorY;
          if (VELOCITY(p)->x < 0) {
            VELOCITY(p)->x = -PIXEL(2);
          } else {
            VELOCITY(p)->x = PIXEL(2);
          }
        }
      }
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        done = TRUE;
      }
      UpdateSpriteAnimation(p);
      cmdIdx = (p->motion).cmdIdx;
      if ((cmdIdx == 2 || cmdIdx == 3 || cmdIdx == 4) || (cmdIdx == 8 || cmdIdx == 9 || cmdIdx == 10)) {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[10]);
      } else {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[8]);
      }
      if (done == TRUE) p->mode[2]++;
      break;
    }
    case 4: {
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = -PIXEL(1);
      p->unk_b9 = 0;
      Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[8]);
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      s8 cmdIdx;
      p->pos.y += VELOCITY(p)->y;
      p->pos.y += Collision_PushOutDown(p->pos.x, p->pos.y - PIXEL(14));
      UpdateSpriteAnimation(p);
      cmdIdx = (p->motion).cmdIdx;
      if ((cmdIdx == 2 || cmdIdx == 3 || cmdIdx == 4) || (cmdIdx == 8 || cmdIdx == 9 || cmdIdx == 10)) {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[10]);
      } else {
        Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[8]);
      }
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      if (((p->pos.x - pZero2->pos.x > 0) ? (p->pos.x - pZero2->pos.x > PIXEL(240)) : (pZero2->pos.x - p->pos.x > PIXEL(240))) || ((p->pos.y - pZero2->pos.y > 0) ? (p->pos.y - pZero2->pos.y > PIXEL(160)) : (pZero2->pos.y - p->pos.y > PIXEL(160)))) {
        p->work[1] = 1;
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      } else {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 FUN_08067f18(Batring* p) { return TRUE; }

// 電撃でしびれている間, エフェクトが消えたらモード 2 に戻る
static void Batring_Mode5(Batring* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[3]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[2]);
    p->elfx = NULL;
    p->elementHit = 0;
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

static bool32 FUN_08067f6c(Batring* p) { return TRUE; }

static void Batring_Mode6(Batring* p) {}

static bool32 FUN_08067f74(Batring* p) { return TRUE; }

// 凍っている間は床まで落ちて止まり, エフェクトが消えたらモード 2 に戻る
static void Batring_Mode7(Batring* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[3]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + VELOCITY(p)->y + PIXEL(14))) {
        VELOCITY(p)->y = 0;
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(14);
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->elementHit = 0;
    Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[2]);
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

static bool32 FUN_08068014(Batring* p) { return TRUE; }

// ロッドで吹き飛ばされて減速しながら飛び, 壁に当たるか体力が残っていなければ死ぬ, 飛び終わったら受けた属性に応じたモードへ移る
static void Batring_Mode8(Batring* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBatringHitboxDefs[12]);
      p->work[2] = 26;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      TileAttr attr = Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y + VELOCITY(p)->y);
      if ((attr & 0xF) == SHAPE_BLOCK) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        return;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.06));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.06));
      if (Element_IsEffectDone(p->elfx)) {
        p->elementHit = 0;
        p->elfx = NULL;
      }
      if (--p->work[2] == 0) {
        if (p->elfx != NULL) {
          if (p->elementHit == 1) {
            if ((p->body).hp <= 1) {
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 5, p->mode[2] = 0;
            }
          } else if (p->elementHit == 2) {
            if ((p->body).hp <= 1) {
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 7, p->mode[2] = 0;
            }
          } else {
            if ((p->body).hp <= 1) {
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 2, p->mode[2] = 0;
            }
          }
        } else {
          if ((p->body).hp <= 1) {
            SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          } else {
            p->mode[1] = 2, p->mode[2] = 0;
          }
        }
      }
      break;
    }
  }
}

static bool8 Batring_ApplyElementHit(Batring* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sBatringElementCoord);
    if (p->mode[1] != 8) {
      if (p->elfx != NULL) {
        if ((p->body).hitElement == ELEMENT_THUNDER) {
          p->elementHit = 1;
          p->mode[1] = 5, p->mode[2] = 0;
        } else if ((p->body).hitElement == ELEMENT_ICE) {
          p->elementHit = 2;
          p->mode[1] = 7, p->mode[2] = 0;
        }
      }
    } else if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->elementHit = 1;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->elementHit = 2;
      }
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, ロッドで叩かれたらゼロから離れる向きに吹き飛ぶ (モード 8)
static void Batring_OnHit(HitboxBody* body, Coords32* c1, Coords32* _) {
  const HitboxDef* def = (body->opponent)->hitDef;
  Batring* p;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    p = (Batring*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c1->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
  // type == ATK_ROD かつ flags に ATKFLAG_ENCHANTABLE (ゼロのリコイルロッド) を 1 ワードで見る
  if ((def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    p = (Batring*)body->owner;
    if (p->mode[1] != 8) {
      s32 dx, dy, y, len;
      if ((p->body).status & BODY_STATUS_DEAD) {
        IsFrozen((Entity*)p);
      }
      UNK_COORD(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y + PIXEL(16);
      UNK_COORD(p)->y = dy = y - pZero2->pos.y;
      len = Sqrt((dx >> 2) * (dx >> 2) + (dy >> 2) * (dy >> 2)) * 4;
      if (len != 0) {
        UNK_COORD(p)->x = (UNK_COORD(p)->x * PIXEL(1)) / len;
        UNK_COORD(p)->y = (UNK_COORD(p)->y * PIXEL(1)) / len;
      } else {
        if (pZero2->pos.x > p->pos.x) {
          UNK_COORD(p)->x = -PIXEL(1);
        } else {
          UNK_COORD(p)->x = PIXEL(1);
        }
        UNK_COORD(p)->y = len;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(UNK_COORD(p)->x, PIXEL(7));
      VELOCITY(p)->y = Q8_MUL_FLOOR(UNK_COORD(p)->y, PIXEL(7));
      p->mode[1] = 8, p->mode[2] = 0;
    }
  }
}
