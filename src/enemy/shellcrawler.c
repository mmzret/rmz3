#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Shellcrawler {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 hitDx;          // 0xB4, 攻撃を受けたときのゼロとの x の差
  Entity* elfx;       // 0xB8, Element FX
  bool8 shellBroken;  // 0xBC, 殻が壊れた
  u8 burstCount;      // 0xBD, 殻が壊れたあとの連射で撃った数, 3 発で 60 フレーム休む
  u8 unk_be[6];       // 0xBE
} Shellcrawler;
static_assert(sizeof(Shellcrawler) == sizeof(Enemy));

typedef void (*ShellcrawlerFunc)(Shellcrawler*);

VFX* CreateShellcrawlerDebrisBody(Entity* e);
void CreateShellcrawlerDebrisParts(Entity* e, Coords32* c);
void CreateShellcrawlerDebrisShell(Entity* e, u8 n);
void CreateProjectile43(Coords32* c, s32 dx);

// Shellcrawler_Update の属性エフェクトの位置
static Coords32 sShellcrawlerElementCoord = {0, -2048};  // 0x080FF05C

static void Shellcrawler_Init(Shellcrawler* p);
static void Shellcrawler_Update(Shellcrawler* p);
static void Shellcrawler_Die(Shellcrawler* p);

const EnemyRoutine gShellcrawlerRoutine = {
    [ENTITY_INIT] = (void*)Shellcrawler_Init,
    [ENTITY_UPDATE] = (void*)Shellcrawler_Update,
    [ENTITY_DIE] = (void*)Shellcrawler_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static const HitboxDef sShellcrawlerHitboxDefs[16] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFDF},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(10), -PIXEL(8), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(10), -PIXEL(8), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFDF},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(10), -PIXEL(8), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(10), -PIXEL(8), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFDF},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFDF},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFDF},
     range : {PIXEL(0), -PIXEL(10), PIXEL(20), PIXEL(20)},
     },
};

static void Shellcrawler_CheckFallOrHit(Shellcrawler* p);
static void Shellcrawler_CheckFall(Shellcrawler* p);
static void Shellcrawler_CheckFallOrRecoil(Shellcrawler* p);
static void nop_080964bc(Shellcrawler* p);

static void Shellcrawler_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

static const ShellcrawlerFunc sShellcrawlerUpdates1[11] = {
    Shellcrawler_CheckFallOrHit,
    nop_080964bc,
    Shellcrawler_CheckFall,
    Shellcrawler_CheckFallOrRecoil,
    Shellcrawler_CheckFallOrRecoil,
    Shellcrawler_CheckFall,
    Shellcrawler_CheckFallOrRecoil,
    Shellcrawler_CheckFallOrRecoil,
    Shellcrawler_CheckFallOrRecoil,
    nop_080964bc,
    nop_080964bc,
};

static void Shellcrawler_Mode0(Shellcrawler* p);
static void Shellcrawler_Mode1(Shellcrawler* p);
static void Shellcrawler_Mode2(Shellcrawler* p);
static void Shellcrawler_Mode3(Shellcrawler* p);
static void Shellcrawler_Mode4(Shellcrawler* p);
static void Shellcrawler_Mode5(Shellcrawler* p);
static void Shellcrawler_Mode6(Shellcrawler* p);
static void Shellcrawler_Mode7(Shellcrawler* p);
static void Shellcrawler_Mode8(Shellcrawler* p);
static void Shellcrawler_Mode9(Shellcrawler* p);
static void Shellcrawler_Mode10(Shellcrawler* p);

static const ShellcrawlerFunc sShellcrawlerUpdates2[11] = {
    Shellcrawler_Mode0,
    Shellcrawler_Mode1,
    Shellcrawler_Mode2,
    Shellcrawler_Mode3,
    Shellcrawler_Mode4,
    Shellcrawler_Mode5,
    Shellcrawler_Mode6,
    Shellcrawler_Mode7,
    Shellcrawler_Mode8,
    Shellcrawler_Mode9,
    Shellcrawler_Mode10,
};

static void Shellcrawler_Death0(Shellcrawler* p);
static void Shellcrawler_Death1(Shellcrawler* p);
static void Shellcrawler_Death2(Shellcrawler* p);
static void Shellcrawler_Mode10(Shellcrawler* p);

static const ShellcrawlerFunc sShellcrawlerDeads[4] = {
    Shellcrawler_Death0,
    Shellcrawler_Death1,
    Shellcrawler_Death2,
    Shellcrawler_Mode10,
};

// 左右の足もとのどちらかのすぐ下 (PIXEL(4.25) 未満) に床があるか
static bool8 Shellcrawler_IsOnFloor(Shellcrawler* p) {
  bool8 ret = FALSE;
  s32 y;
  y = Collision_FindFloorY(p->pos.x + PIXEL(10), p->pos.y);
  if (y - p->pos.y < PIXEL(4.25)) ret = TRUE;
  y = Collision_FindFloorY(p->pos.x - PIXEL(10), p->pos.y);
  if (y - p->pos.y < PIXEL(4.25)) ret = TRUE;
  return ret;
}

// 左右の足もとで床にわずかに (PIXEL(4) 未満) めり込んでいれば押し上げて着地したかを返す (左は FindFloorY を押し出し量として使っている)
static bool8 Shellcrawler_Land(Shellcrawler* p) {
  bool8 ret = FALSE;
  s32 a = Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y);
  s32 b = Collision_FindFloorY(p->pos.x - PIXEL(10), p->pos.y);
  if (a < b) {
    if (a < 0 && a > -PIXEL(4)) {
      p->pos.y += a;
      ret = TRUE;
    }
  } else if (b < 0 && b > -PIXEL(4)) {
    p->pos.y += b;
    ret = TRUE;
  }
  return ret;
}

// 床に沿わせ, 進む向きの前が壁なら押し出して 1 を, 前の足もとに床がなければ 2 を返す
static u8 Shellcrawler_CheckFront(Shellcrawler* p) {
  s32 n, ofs, y;
  bool32 isRight;
  y = Collision_FindFloorY(p->pos.x, p->pos.y);
  if (y - p->pos.y < PIXEL(4.25)) p->pos.y = y;
  isRight = VELOCITY(p)->x > 0;
  // IDIOM(plus-minus-n)
  ofs = isRight * PIXEL(20) - PIXEL(10);
  y = p->pos.y - PIXEL(8);
  if (isRight) {
    n = Collision_PushOutLeft(p->pos.x + ofs, y);
    if (n < 0) {
      p->pos.x += n;
      return 1;
    }
  } else {
    n = Collision_PushOutRight(p->pos.x + ofs, y);
    if (n > 0) {
      p->pos.x += n;
      return 1;
    }
  }
  y += PIXEL(16);
  if (!Collision_GetAttrAt(p->pos.x + ofs, y)) return 2;
  return 0;
}

// 殻を開いている間の当たり判定 (work[0] == 4) は Mode9 に, 本体は改造カードで HP を決めて床に置き, 種類に応じて向きを決めて最初の更新をする
static void Shellcrawler_Init(Shellcrawler* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  if (p->work[0] == 4) {
    p->mode[1] = 9;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sShellcrawlerHitboxDefs[6], 1, NULL);
    HitboxBody_SetOnHit(Shellcrawler_OnHit, &p->body);
  } else {
    p->mode[1] = 0;
    p->flags |= FLIPABLE;
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    if (FLAG(gSystemSaveData.flags, MOD_SHELLCRAWLER) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sShellcrawlerHitboxDefs, 16, NULL);
    } else {
      INIT_BODY(p, sShellcrawlerHitboxDefs, 12, NULL);
    }
    HitboxBody_SetOnHit(Shellcrawler_OnHit, &p->body);
    SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 1));
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (p->work[0] == 0) {
      SET_FACING(p, pZero2->pos.x - p->pos.x > 0);
    } else if (p->work[0] == 2) {
      SET_FACING(p, FALSE);
    } else {
      SET_FACING(p, TRUE);
    }
    p->work[0] = 0;
    p->shellBroken = FALSE;
    p->elfx = NULL;
  }
  Shellcrawler_Update(p);
}

// 倒されたら倒れ方を決め, 画面から離れたら消える, 属性攻撃でエフェクトを付け, 凍っている間は 1 回だけ更新して止まり, エフェクト中は落ちるだけ, そうでなければ mode[1] の判定と処理を呼ぶ
static void Shellcrawler_Update(Shellcrawler* p) {
  Coords32 c = sShellcrawlerElementCoord;
  if ((p->body).status & BODY_STATUS_DEAD) {
    if (p->work[0] != 4) {
      u8 mode = p->mode[1];
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      if (((p->body).status & BODY_STATUS_SLASHED) && !((p->body).status & BODY_STATUS_HIT_BY_ENCHANTABLE)) {
        p->mode[1] = 1;
      } else if ((p->body).status & BODY_STATUS_RECOILED) {
        p->mode[1] = 3;
      } else {
        p->mode[1] = 0;
      }
      p->mode[3] = mode;
      Shellcrawler_Die(p);
      return;
    }
  } else if (p->work[0] != 4) {
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(128)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE) && p->mode[1] != 10) {
      p->elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &c);
      if (p->elfx != NULL) {
        if (p->work[0] == 0) {
          Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[4]);
        } else {
          Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[12]);
        }
        UNK_COORD(p)->y = VELOCITY(p)->y;
        VELOCITY(p)->y = 0;
      }
    }
    if (p->mode[1] != 10 && p->elfx == NULL) {
      if (p->mode[3] == 0 && IsFrozen(p)) p->mode[3] = 1;
      if (p->mode[3] != 0) {
        if (p->mode[3] == 1) {
          UpdateSpriteAnimation(p);
          p->mode[3] = 2;
        }
        if (!IsFrozen(p)) p->mode[3] = 0;
        if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) != (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) return;
      }
    }
    if (p->elfx != NULL && p->mode[1] != 10) goto elfx;
  }
  (sShellcrawlerUpdates1[p->mode[1]])(p);
  (sShellcrawlerUpdates2[p->mode[1]])(p);
  return;
elfx:
  {
    if (Element_IsEffectDone(p->elfx)) {
      if (p->work[0] == 0) {
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[0]);
      } else {
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[2]);
      }
      p->elfx = NULL;
      VELOCITY(p)->y = UNK_COORD(p)->y;
    } else if (!IsFrozen(p) && Collision_PushOutUp(p->pos.x - PIXEL(10), p->pos.y) >= 0 && Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y) >= 0) {
      s32 n;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x - PIXEL(8), p->pos.y);
      if (n < 0) p->pos.y += n;
      n = Collision_PushOutUp(p->pos.x + PIXEL(8), p->pos.y);
      if (n < 0) p->pos.y += n;
    }
    if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 10, p->mode[2] = 0;
  }
}

// メットール化が有効なら消え, そうでなければモードに応じた倒れ方を呼ぶ
static void Shellcrawler_Die(Shellcrawler* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sShellcrawlerDeads[p->mode[1]])(p);
}

// 攻撃を受けたらゼロとの x の差を覚え, 殻が初めて壊れたら破片を飛ばして Mode7 に移る (殻を開いている間の当たり判定を消すところは link を先に NULL にしていて, 0 番地を書き換える)
static void Shellcrawler_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Shellcrawler* p = (Shellcrawler*)body->owner;
  p->hitDx = pZero2->pos.x - p->pos.x;
  if (body->hitStatus & BODY_STATUS_WHITE) {
    if (p->work[0] == 4) {
      p = (Shellcrawler*)p->owner;
    } else if (p->mode[1] == 3 || p->mode[1] == 4 || p->mode[1] == 8) {
      return;
    }
    if (!p->shellBroken) {
      p->shellBroken = TRUE;
      if (p->work[0] != 4 && p->link != NULL) {
        Entity* q;
        p->link = NULL;
        q = p->link;
        q->flags &= ~DISPLAY;
        q->flags &= ~FLIPABLE;
        EXIT_BODY(q);
        SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
      }
      p->work[0] = 1;
      p->mode[1] = 7, p->mode[2] = 0;
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 8));
      UpdateSpriteAnimation(p);
      if (p->elfx == NULL) {
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[2]);
      } else {
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[12]);
      }
      CreateShellcrawlerDebrisShell((Entity*)p, p->hitDx > 0);
    }
  }
}

// 足もとに床がなければ Mode1 で落ち, 攻撃を受けたら Mode5 に移る
static void Shellcrawler_CheckFallOrHit(Shellcrawler* p) {
  if (!Shellcrawler_IsOnFloor(p)) {
    p->mode[1] = 1, p->mode[2] = 0;
  } else if ((p->body).status & BODY_STATUS_WHITE) {
    p->mode[1] = 5, p->mode[2] = 0;
  }
}

// 足もとに床がなければ Mode1 で落ちる
static void Shellcrawler_CheckFall(Shellcrawler* p) {
  if (!Shellcrawler_IsOnFloor(p)) p->mode[1] = 1, p->mode[2] = 0;
}

// 足もとに床がなければ Mode1 で落ち, リコイルロッドで突かれたら Mode10 に移る
static void Shellcrawler_CheckFallOrRecoil(Shellcrawler* p) {
  if (!Shellcrawler_IsOnFloor(p)) p->mode[1] = 1, p->mode[2] = 0;
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 10, p->mode[2] = 0;
}

static void nop_080964bc(Shellcrawler* _) {}

// 向いている方へゆっくり 96 フレーム歩き (壁や段差で引き返す, 後ろ向きに進むときは後ずさりのアニメ), 歩き終えたら Mode2 で殻を開く
static void Shellcrawler_Mode0(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 96;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(0.25);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(0.25) * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(is-behind-temp): 前へ動いているか
      s8 toLeft = VELOCITY(p)->x < 0;
      if (IS_BEHIND(p, toLeft)) {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 0));
      } else {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 2));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      } else {
        p->pos.x += VELOCITY(p)->x;
        if (Shellcrawler_CheckFront(p)) {
          VELOCITY(p)->x = -VELOCITY(p)->x;
          p->mode[2] = 1;
        }
        UpdateSpriteAnimation(p);
      }
      break;
    }
  }
}

// 落ちて床に着いたら, 殻があれば Mode0 に, 壊れていれば Mode6 に移る
static void Shellcrawler_Mode1(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      if (p->work[0] == 0) {
        if (VELOCITY(p)->x < 0) {
          SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 0));
        } else {
          SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 2));
        }
      } else if (VELOCITY(p)->x < 0) {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 15));
      } else {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 5));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      Shellcrawler_CheckFront(p);
      if (Shellcrawler_Land(p)) {
        if (p->work[0] == 0) {
          p->mode[1] = 0;
        } else {
          p->mode[1] = 6;
        }
        p->mode[2] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 殻を開いて砲を出すアニメを流して Mode3 に移る
static void Shellcrawler_Mode2(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

// 殻を開いている間の見えない当たり判定 (work[0] == 4) を作り, 30 フレーム溜めてから Mode8 で撃つ
static void Shellcrawler_Mode3(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      Shellcrawler* q = AllocEntityLast(gEnemyHeaderPtr);
      if (q != NULL) {
        INIT_ENEMY_ROUTINE(q, ENEMY_SHELLCRAWLER);
        q->work[0] = 4;
        q->owner = (Entity*)p;
      }
      p->link = (Entity*)q;
      Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[8]);
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 14));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 15) PlaySound(SE_SHELL_CRAWLER);
      if (p->work[2] == 0) p->mode[1] = 8, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 殻を閉じるアニメを流し, 殻を開いている間の当たり判定 (link) を消して Mode0 に戻る
static void Shellcrawler_Mode4(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 16));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        Entity* q;
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[0]);
        q = p->link;
        if (q != NULL) {
          q->flags &= ~DISPLAY;
          q->flags &= ~FLIPABLE;
          EXIT_BODY(q);
          SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
          p->link = NULL;
        }
        p->mode[1] = 0;
        p->mode[2] = 1;
        p->work[2] = 96;
      }
      break;
    }
  }
}

// 攻撃を受けた衝撃で 2 フレーム後ろへ下がってから, 殻があれば Mode0 に, 壊れていれば Mode6 に戻る
static void Shellcrawler_Mode5(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 1));
      UNK_COORD(p)->x = VELOCITY(p)->x;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= (p->hitDx > 0) ? PIXEL(1) * 2 : 0;
      p->work[3] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      Shellcrawler_CheckFront(p);
      if (p->work[2] > 1) p->work[2]--;
      if (--p->work[3] == 0) {
        VELOCITY(p)->x = UNK_COORD(p)->x;
        if (p->work[0] == 0) {
          p->mode[1] = 0;
        } else {
          p->mode[1] = 6;
        }
        p->mode[2] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 殻が壊れたあと, 加速しながら往復して 6 フレームごとに前へ弾を撃ち, 3 発撃つと 60 フレーム休む
static void Shellcrawler_Mode6(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      p->work[3] = 6;
      p->burstCount = 0;
      VELOCITY(p)->x = (p->flags & X_FLIP) ? -1 : 1;
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = 16;
      UNK_COORD(p)->x -= (p->flags & X_FLIP) ? 16 * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (VELOCITY(p)->x < 0) {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 15));
      } else {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 5));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (p->work[2] != 0) {
        p->work[2]--;
      } else if (--p->work[3] == 0) {
        Coords32 c;
        s32 isRight;
        p->work[3] = 6;
        p->burstCount++;
        if (p->burstCount == 3) {
          p->burstCount = 0;
          p->work[2] = 60;
        }
        isRight = (p->flags & X_FLIP) != 0;
        // FAKEMATCH(plus-minus-n)
        c.x = p->pos.x - PIXEL(12);
        c.x += isRight * PIXEL(24);
        c.y = p->pos.y - PIXEL(10);
        PlaySound(SE_ENEMY_SHOT);
        CreateLemon(&c, -PIXEL(3), isRight * 128 - 128);
      }
      p->pos.x += VELOCITY(p)->x;
      if (abs(VELOCITY(p)->x) < PIXEL(1.25)) VELOCITY(p)->x += UNK_COORD(p)->x;
      if (Shellcrawler_CheckFront(p)) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
        p->mode[2] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 殻が壊れた衝撃で 2 フレーム後ろへ下がってから Mode6 に移る
static void Shellcrawler_Mode7(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 8));
      UNK_COORD(p)->x = VELOCITY(p)->x;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= (p->hitDx > 0) ? PIXEL(1) * 2 : 0;
      p->work[3] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      Shellcrawler_CheckFront(p);
      if (p->work[2] > 1) p->work[2]--;
      if (--p->work[3] == 0) {
        VELOCITY(p)->x = UNK_COORD(p)->x;
        p->mode[1] = 6, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 砲を構えて 8 フレーム待ち, 前へチャージショットを撃って, 撃つアニメが終わったら Mode4 で殻を閉じる
static void Shellcrawler_Mode8(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 4));
      p->work[2] = 8;
      p->mode[2]++;
      UpdateSpriteAnimation(p);
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] == 2) {
        Coords32 c;
        bool32 isRight = (p->flags & X_FLIP) != 0;
        // FAKEMATCH(plus-minus-n)
        c.x = p->pos.x - PIXEL(16);
        c.x += isRight * PIXEL(32);
        c.y = p->pos.y - PIXEL(10);
        // IDIOM(plus-minus-n)
        CreateProjectile43(&c, isRight * PIXEL(6) - PIXEL(3));
      }
      p->work[2]++;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 4, p->mode[2] = 0;
      break;
    }
  }
}

// 殻を開いている間, 親に重なる見えない当たり判定 (work[0] == 4) として親についていく, 親が倒れるかメットール化で消える
static void Shellcrawler_Mode9(Shellcrawler* p) {
  Shellcrawler* parent = (Shellcrawler*)p->owner;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (parent->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[0]);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (parent->elfx == NULL) {
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[0]);
      } else {
        Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[14]);
      }
      p->pos.x = parent->pos.x;
      p->pos.y = parent->pos.y;
      break;
    }
  }
}

// 倒れたら判定を消し, 煙と破片を出してアイテム, スコア, ディスクの判定をして消える
static void Shellcrawler_Death0(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      CreateShellcrawlerDebrisParts((Entity*)p, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      TryDropItem(2, &p->pos);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// 斬られたら殻と体の破片を飛ばし, ゼロから離れる向きに滑って 20 フレームで煙を出し, アイテム, スコア, ディスクの判定をして消える
static void Shellcrawler_Death1(Shellcrawler* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      bool8 fromRight;
      if (!p->shellBroken) {
        p->shellBroken = TRUE;
        CreateShellcrawlerDebrisShell((Entity*)p, p->hitDx > 0);
      }
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      fromRight = p->hitDx > 0;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), fromRight);
      SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 9));
      VELOCITY(p)->x = PIXEL(2) - fromRight * PIXEL(4);
      p->work[2] = 20;
      EXIT_BODY(p);
      CreateShellcrawlerDebrisBody((Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.94));
      Shellcrawler_CheckFront(p);
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        TryDropItem(2, &p->pos);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

// ゼロから離れる向きに跳ね上がって落ち, 20 フレームか地形に当たったところで煙と破片を出し, アイテム, スコア, ディスクの判定をして消える
static void Shellcrawler_Death2(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      bool8 fromRight;
      EXIT_BODY(p);
      fromRight = p->hitDx > 0;
      VELOCITY(p)->x = PIXEL(2.5) - fromRight * PIXEL(5);
      VELOCITY(p)->y = -PIXEL(4.5);
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        Coords32 c;
        c.x = p->pos.x;
        c.y = p->pos.y + PIXEL(1);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        CreateShellcrawlerDebrisParts((Entity*)p, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        TryDropItem(2, &p->pos);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

// リコイルロッドで突かれたらゼロから離れる向きに吹き飛び, 地形か何かに当たったら倒れる
static void Shellcrawler_Mode10(Shellcrawler* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      Hitbox_SetDefs(&p->body, &sShellcrawlerHitboxDefs[10]);
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 4));
      } else {
        SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 15));
      }
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = p->pos.x - pZero2->pos.x;
      VELOCITY(p)->y = p->pos.y - (pZero2->pos.y + PIXEL(24));
      len = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
      len += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
      len = Sqrt(len) << 8;
      if (len != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
        VELOCITY(p)->x *= 6;
        VELOCITY(p)->y *= 6;
      } else {
        VELOCITY(p)->x = PIXEL(6);
        VELOCITY(p)->y = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) Shellcrawler_Death0(p);
      break;
    }
  }
}
