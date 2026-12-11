#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "pickup.h"
#include "player.h"
#include "player/zero.h"
#include "projectile_id.h"
#include "score.h"
#include "sound.h"
#include "weapon.h"

typedef void (*WeaponCommonFunc)(WeaponCommon*);

static const u8 sShieldGuardElements[4];
static const MotionID gShieldGuardMotions[5];
static const HitboxDef sShieldGuardHitboxDefs[2][5];
static const s16 sShieldGuardCoords[11][2];

static void ShieldGuard_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);
static void ShieldGuard_Update(WeaponCommon* p);

void MenuExit_ShieldGuard(WeaponCommon* p) {
  if (ZERO_B4((p->props).z)->unequippedWeapons & (1 << WEAPON_SHIELD)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Entity* CreateWeaponShieldGuard(Player* z, u8 n) {
  WeaponCommon* p;
  u8 element;

  KillAllWeapons(ZSaber_Delete);
  p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4D(z).mainCopy == WEAPON_SHIELD) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_GUARD);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      element = sShieldGuardElements[(ZERO_B4(z)->status).element];
      SetWeaponElement(0, element);
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_GUARD);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      element = sShieldGuardElements[(ZERO_B4(z)->status).element];
      SetWeaponElement(1, element);
    }
    (p->props).z = z;
    p->work[0] = n, p->work[1] = 0;
  }
  return (void*)p;
}

static void ShieldGuard_Init(WeaponCommon* p) {
  Player* z = (p->props).z;
  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, gShieldGuardMotions[p->work[0]]);

  if (Zero_IsElfUsed(z, ELF_ENETHAS)) {
    ((&p->props)->props)[1][0] = 1;
  } else {
    ((&p->props)->props)[1][0] = 0;
  }

  ((&p->props)->props)[1][1] = 0;
  ((&p->props)->props)[1][2] = 0;
  INIT_BODY(p, &sShieldGuardHitboxDefs[((&p->props)->props)[1][0]][p->work[0]], 1, ShieldGuard_OnHit);
  ShieldGuard_Update(p);
}

static void FUN_08039358(WeaponCommon* p);
static void FUN_08039368(WeaponCommon* p);

static const WeaponCommonFunc sShieldGuardUpdates[5] = {
    FUN_08039358,
    FUN_08039368,
    FUN_08039358,
    FUN_08039358,
    FUN_08039358,
};

// シールドを構えている間, ゼロの構えに合わせてモーションと当たり判定を切り替える
// 残差はレジスタ割り当てのみ (命令数は一致), 原典は &z->shieldGuardID を 1 度だけ計算してスタックに置き最後まで使う, 素直に z->shieldGuardID と書くと途中で計算し直す
// Tier A (2 つの if に分ける), Tier C (宣言順, Zero_IsElfUsed を変数に置かない) は試済, guard = &ZERO_B4(z)->shieldGuardID を条件の前 (カウンタの前 / if の直前) で取ると 255 命令 (番地を作る位置がずれる), 未: Tier C の残り
NON_MATCH static void ShieldGuard_Update(WeaponCommon* p) {
#ifdef NONMATCHING_C
  bool8 enethas;
  u8* guard;
  Player* z = (p->props).z;

  if (z->mode[0] > ENTITY_UPDATE) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    return;
  }

  if (((&p->props)->props)[1][2] <= 99) ((&p->props)->props)[1][2]++;

  // シールドを持ち替えたか, 構えをやめたら消える
  if ((ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_SHIELD)) || (*(guard = &ZERO_B4(z)->shieldGuardID) == SHIELD_GUARD_NONE)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  // エネサスを使っていると, 構えた直後に防いだ弾の数だけ E クリスタルが出る
  enethas = Zero_IsElfUsed(z, ELF_ENETHAS);
  if (enethas) {
    if (((&p->props)->props)[1][2] <= 3) {
      if (((&p->props)->props)[1][0] == 0) {
        Hitbox_SetDefs(&p->body, &sShieldGuardHitboxDefs[1][*guard]);
        ((&p->props)->props)[1][0] = 1;
      }
      if (((&p->props)->props)[1][1] != 0) {
        u8 i;
        for (i = 0; i < ((&p->props)->props)[1][1]; i++) {
          CreatePickupItem(3, UNK_COORD(p), 0);
        }
        PlaySound(SE_UNK_1c);
      }
    } else {
      Hitbox_SetDefs(&p->body, &sShieldGuardHitboxDefs[0][*guard]);
      ((&p->props)->props)[1][0] = 0;
    }
  } else if (((&p->props)->props)[1][0] == 1) {
    Hitbox_SetDefs(&p->body, &sShieldGuardHitboxDefs[0][*guard]);
    ((&p->props)->props)[1][0] = 0;
  }

  if (MOTION_VALUE(p) != gShieldGuardMotions[*guard]) {
    SetSpriteAnimation(p, gShieldGuardMotions[*guard]);
    Hitbox_SetDefs(&p->body, &sShieldGuardHitboxDefs[((&p->props)->props)[1][0]][*guard]);
  }
  SET_FACING(p, (z->flags & X_FLIP) != 0);
  UpdateSpriteAnimation(p);
  (sShieldGuardUpdates[*guard])(p);
  ((&p->props)->props)[1][1] = 0;
#else
  INCFUNC("asm/func/ShieldGuard_Update.inc");
#endif
}

static void ShieldGuard_Die(WeaponCommon* p) { SET_WEAPON_ROUTINE(p, ENTITY_EXIT); }

static void ShieldGuard_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  if (body->hitStatus & BODY_STATUS_GUARDED) {
    Entity* q;
    if ((q = (Entity*)body->opponent->owner, q->kind == ENTITY_PROJECTILE) && (q->id == PROJ_LEMON)) {
      WeaponCommon* p = (WeaponCommon*)body->owner;
      (*UNK_COORD(p)) = q->pos;
      (&p->props)->props[1][1]++;
    }
  }
}

static void FUN_08039358(WeaponCommon* p) {
  Player* z = (p->props).z;
  p->pos.x = z->pos.x;
  p->pos.y = z->pos.y;
}

static void FUN_08039368(WeaponCommon* p) {
  Player* z = (p->props).z;
  if (p->flags & X_FLIP) {
    p->pos.x = z->pos.x + sShieldGuardCoords[z->motion.cmdIdx][0];
  } else {
    p->pos.x = z->pos.x - sShieldGuardCoords[z->motion.cmdIdx][0];
  }
  p->pos.y = z->pos.y + sShieldGuardCoords[z->motion.cmdIdx][1];
}

static const MotionID gShieldGuardMotions[5] = {
    MOTION(CM108_UNK, 0),
    MOTION(CM110_UNK, 0),
    MOTION(CM111_UNK, 0),
    MOTION(CM113_UNK, 0),
    MOTION(CM115_UNK, 0),
};

static const u8 sShieldGuardElements[4] = {0, 1, 2, 3};

static const HitboxDef sShieldGuardHitboxDefs[2][5] = {
    {
     [0] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(-15), PIXEL(-22), PIXEL(16), PIXEL(30)},
        }, [1] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(1), PIXEL(0), PIXEL(16), PIXEL(30)},
        }, [2] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(-15), PIXEL(-21), PIXEL(16), PIXEL(30)},
        }, [3] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(12), PIXEL(-19), PIXEL(16), PIXEL(30)},
        }, [4] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(-14), PIXEL(-18), PIXEL(16), PIXEL(30)},
        }, },
    {
     [0] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(-15), PIXEL(-22), PIXEL(16), PIXEL(30)},
        },   [1] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(1), PIXEL(0), PIXEL(16), PIXEL(30)},
        },            [2] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(-15), PIXEL(-21), PIXEL(16), PIXEL(30)},
        },                     [3] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(12), PIXEL(-19), PIXEL(16), PIXEL(30)},
        },                     [4] = {
          kind : HITBOX_GUARD,
          faction : FACTION_ALLY,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          layer : {noDamage : 0x00000000},
          range : {PIXEL(-14), PIXEL(-18), PIXEL(16), PIXEL(30)},
        }, },
};

static const s16 sShieldGuardCoords[11][2] = {
    {PIXEL(22), -PIXEL(20)},
    {PIXEL(21), -PIXEL(20)},
    {PIXEL(22), -PIXEL(21)},
    {PIXEL(22), -PIXEL(19)},
    {PIXEL(21), -PIXEL(19)},
    {PIXEL(20), -PIXEL(19)},
    {PIXEL(21), -PIXEL(20)},
    {PIXEL(22), -PIXEL(21)},
    {PIXEL(22), -PIXEL(19)},
    {PIXEL(21), -PIXEL(19)},
    {PIXEL(20), -PIXEL(19)},
};

const WeaponRoutine gShieldGuardRoutine = {
    [ENTITY_INIT] = (void*)ShieldGuard_Init,
    [ENTITY_UPDATE] = (void*)ShieldGuard_Update,
    [ENTITY_DIE] = (void*)ShieldGuard_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};
