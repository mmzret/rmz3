#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

static void Zero_StartWalkAttack(Player*);
static void Zero_TryWalkAttack(Player*);
static void Zero_WalkAttackNop(Player*);
void Zero_WalkAttack(Player* z);

static void Zero_WalkOnBuster(Player*);
static void Zero_WalkOnSaber(Player*);
static void Zero_WalkOnRod(Player*);
static void Zero_WalkOnShield(Player*);

void Zero_UpdateWalkAttack(Player* z) {
  static const PlayerFunc sAttackRoutines[] = {
      [ATTACK_STATE_INIT] = Zero_StartWalkAttack,
      [ATTACK_STATE_READY] = Zero_TryWalkAttack,
      [ATTACK_STATE_NOP] = Zero_WalkAttackNop,
      [ATTACK_STATE_ATTACKING] = Zero_WalkAttack,
  };  // 0x0835E624
  (sAttackRoutines[ZERO_B4(z)->attackState8[0]])(z);
}

static void Zero_StartWalkAttack(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_READY;
  Zero_TryWalkAttack(z);
}

// 攻撃できれば攻撃を始める, できなくても強制する武器 (forceWeapon) があればその武器で始める
static void Zero_TryWalkAttack(Player* z) {
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->forceWeapon = 0xFF;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WalkAttack(z);
  } else if (ZERO_B4(z)->forceWeapon != 0xFF) {
    ZERO_B4(z)->usingWeapon = ZERO_B4(z)->forceWeapon;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WalkAttack(z);
  } else {
    ZERO_B4(z)->forceWeapon |= 0xFF;
  }
}

static void Zero_WalkAttackNop(Player* z) {}

void Zero_WalkAttack(Player* z) {
  static const PlayerFunc sWeaponRoutines[] = {
      [WEAPON_BUSTER] = Zero_WalkOnBuster,
      [WEAPON_SABER] = Zero_WalkOnSaber,
      [WEAPON_ROD] = Zero_WalkOnRod,
      [WEAPON_SHIELD] = Zero_WalkOnShield,
  };
  (sWeaponRoutines[ZERO_B4(z)->usingWeapon])(z);
}

static void Zero_WalkBuster0(Player*);
static void Zero_WalkBuster1(Player*);
static void Zero_WalkBuster2(Player*);
static void Zero_WalkBuster3(Player*);

// 歩きながらバスターを撃つ段階 (attackState8[1]) ごとの処理を呼ぶ
static void Zero_WalkOnBuster(Player* z) {
  static const PlayerFunc sBusterSteps[] = {
      [BUSTER_SHOOT] = Zero_WalkBuster0,
      [BUSTER_MOTION_1] = Zero_WalkBuster1,
      [BUSTER_MOTION_2] = Zero_WalkBuster2,
      [BUSTER_COOLDOWN] = Zero_WalkBuster3,
  };
  (sBusterSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// 歩きながらバスターを撃つ, 弾が出せなければやめる, 歩いていたなら走りのモーションと同じコマから撃つモーションを始める
static void Zero_WalkBuster0(Player* z) {
  Weapon* w = Zero_CreateBuster(z, -PIXEL(32), -PIXEL(18), (z->flags & X_FLIP) != 0);
  if (w == NULL) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  } else {
    if (ZERO_B4(z)->prevMode == ZERO_GROUND && ZERO_B4(z)->prevPhase == GROUND_WALK) {
      GotoSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 0), z->motion.cmdIdx, z->motion.duration);
    } else {
      SetSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 0));
    }
    ZERO_B4(z)->atkCooltime = 2;
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_1;
    Zero_WalkBuster1(z);
  }
}

// 歩きながら撃つモーションの 1 段目, atkCooltime が切れたら次の段に移る
static void Zero_WalkBuster1(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM009_ZERO_BUSTER_WALK, 0)) {
    GotoSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 0), 0, 1);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
    GotoSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 1), z->motion.cmdIdx, z->motion.duration);
    ZERO_B4(z)->atkCooltime = 4;
  }
}

// 歩きながら撃つモーションの 2 段目, atkCooltime が切れたら次の段に移る
static void Zero_WalkBuster2(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM009_ZERO_BUSTER_WALK, 1)) {
    GotoSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 1), 0, 1);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
    GotoSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 2), z->motion.cmdIdx, z->motion.duration);
    ZERO_B4(z)->atkCooltime = 16;
  }
}

// 撃った後の硬直, 終わったら歩きのモーションに戻る, その間も次の攻撃を受け付ける
static void Zero_WalkBuster3(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m != MOTION(CM009_ZERO_BUSTER_WALK, 2)) {
    GotoSpriteAnimation(z, MOTION(CM009_ZERO_BUSTER_WALK, 2), 0, 1);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    GotoSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0), z->motion.cmdIdx, z->motion.duration);
  }

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WalkAttack(z);
  }
}

static void Zero_WalkSaber0(Player*);
static void Zero_WalkSaber1(Player*);
static void Zero_WalkSaber2(Player*);

// 歩きながらセイバーを振る, 振っている間はシールドを構えられない, 動けないときは立ち止まって振る
static void Zero_WalkOnSaber(Player* z) {
  static const PlayerFunc sSaberSteps[] = {
      [WALK_SABER_INPUT] = Zero_WalkSaber0,
      [WALK_SABER_1] = Zero_WalkSaber1,
      [WALK_SABER_2] = Zero_WalkSaber2,
  };
  if (ZERO_B4(z)->chargeSaberCarryOver) {
    z->mode[2] = GROUND_IDLE;
    Zero_IdleOnSaber(z);
    return;
  }

  ZERO_B4(z)->cannotShield = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sSaberSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// チャージしていれば立ち止まってチャージ斬り, そうでなければ歩きながら斬る
static void Zero_WalkSaber0(Player* z) {
  u8 charge;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }

  if (ZERO_B4(z)->input.cmdForwardDown.step == COMMAND_STEP_DONE) {
    charge = FULL_CHARGE;
  }

  if (charge == FULL_CHARGE) {
    ZERO_B4(z)->cannotMove = TRUE;
    ZERO_B4(z)->cannotShield = TRUE;
    z->mode[2] = GROUND_IDLE;
    z->mode[3] = IDLE_STEP_0;
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_CHARGE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleChargeSaber(z);
  } else {
    ZERO_B4(z)->attackState8[1] = WALK_SABER_1;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WalkSaber1(z);
  }
}

// 歩きながら斬る 1 段目, 走りのモーションと同じコマから斬るモーションを始める
static void Zero_WalkSaber1(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    GotoSpriteAnimation(z, MOTION(CM021_ZERO_SABER_RUN_1, 0), z->motion.cmdIdx, z->motion.duration);
    CreateWeaponSaber(z, SABER_WALK);
    ZERO_B4(z)->atkCooltime = 2;
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM021_ZERO_SABER_RUN_1, 0));
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[1] = WALK_SABER_2;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WalkSaber2(z);
  }
}

// 歩きながら斬る 2 段目, 終わったら歩きのモーションに戻る
static void Zero_WalkSaber2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    GotoSpriteAnimation(z, MOTION(CM022_ZERO_SABER_RUN_2, 0), z->motion.cmdIdx, z->motion.duration);
    ZERO_B4(z)->atkCooltime = 14;
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM022_ZERO_SABER_RUN_2, 0));
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    GotoSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0), z->motion.cmdIdx, z->motion.duration);
  }
}

// ロッドは歩きながら振れないので立ち止まって振る
static void Zero_WalkOnRod(Player* z) {
  z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  Zero_IdleOnRod(z);
}

static void Zero_WalkHandleShieldInput(Player*);
static void Zero_WalkShield1(Player*);
static void Zero_WalkShield2(Player*);
static void Zero_WalkShieldThrow(Player*);
static void Zero_WalkShieldSweep(Player*);
static void Zero_WalkOrbitShield(Player*);

// 0x0802E828
// 歩きながらシールドを構えている間はダッシュできない, シールドをどちらの枠にも入れていなければやめる
static void Zero_WalkOnShield(Player* z) {
  static const PlayerFunc sShieldRoutines[] = {
      [SHIELD_INPUT] = Zero_WalkHandleShieldInput,
      [SHIELD_GUARD] = Zero_WalkShield1,
      [SHIELD_UNGUARD] = Zero_WalkShield2,
      [SHIELD_THROW] = Zero_WalkShieldThrow,
      [SHIELD_SWEEP] = Zero_WalkShieldSweep,
      [SHIELD_ORBIT] = Zero_WalkOrbitShield,
  };
  if ((ZERO_B4(z)->status.weapons[0] != WEAPON_SHIELD) && (ZERO_B4(z)->status.weapons[1] != WEAPON_SHIELD)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    GotoSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0), z->motion.cmdIdx, z->motion.duration);
    return;
  }

  ZERO_B4(z)->cannotDash = TRUE;
  (sShieldRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x0802E890
// 歩きながらシールドの入力を見て, チャージやコマンドと EX スキルでシールドの使い方を決める
static void Zero_WalkHandleShieldInput(Player* z) {
  u8 charge;
  bool8 orbitCmd = FALSE;

  // シールドのボタンを押したままのあいだはチャージしたシールドを投げない
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SHIELD) {
    charge = Zero_GetWeaponCharge(z, FALSE);
    if (ZERO_B4(z)->input.pad & PAD_MAIN) {
      charge = NO_CHARGE;
    } else {
      CHECK_SHIELD_COMMAND(z, ZERO_B4(z), charge, orbitCmd);
    }
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
    if (ZERO_B4(z)->input.pad & PAD_SUB) {
      charge = NO_CHARGE;
    } else {
      CHECK_SHIELD_COMMAND(z, ZERO_B4(z), charge, orbitCmd);
    }
  }

  // チャージしていれば EX スキルに応じて投げ方を変え, そうでなければ構える
  if (charge == FULL_CHARGE) {
    if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_ORBIT)) && ((ZERO_B4(z)->input.pad & PAD_DOWN) || orbitCmd)) {
      ZERO_B4(z)->attackState8[1] = SHIELD_ORBIT;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_WalkOrbitShield(z);
    } else if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SWEEP)) >> EXSKILL_ID_SWEEP) {
      ZERO_B4(z)->attackState8[1] = SHIELD_SWEEP;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_WalkShieldSweep(z);
    } else {
      // 歩きながらは投げられないので立ち止まって投げる
      z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
      ZERO_B4(z)->attackState8[1] = SHIELD_THROW;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleShieldThrow(z);
    }
  } else if (Zero_IsAttackOK(z, NULL) == ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_GUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WalkShield1(z);
  } else {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    GotoSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0), z->motion.cmdIdx, z->motion.duration);
  }
}

// 0x0802E9E8
// 歩きながらシールドを構える, 構えている間にほかの武器で攻撃したらそちらへ, ボタンを離したら構えを解く
static void Zero_WalkShield1(Player* z) {
  u8 ok;
  MotionID m;
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_WALK;
  m = MOTION_VALUE(z);
  if (m != MOTION(CM042_ZERO_SHIELD_WALK, 0)) {
    if (ZERO_B4(z)->prevMode == ZERO_GROUND && ZERO_B4(z)->prevPhase == GROUND_WALK) {
      GotoSpriteAnimation(z, MOTION(CM042_ZERO_SHIELD_WALK, 0), z->motion.cmdIdx, z->motion.duration);
    } else {
      SetSpriteAnimation(z, MOTION(CM042_ZERO_SHIELD_WALK, 0));
    }
  }

  if (ZERO_B4(z)->attackState8[2] == 0) {
    CreateWeaponShieldGuard(z, SHIELD_GUARD_WALK);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  ok = Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon);
  if (ok == ATTACK_INPUT_PRESSED) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WalkAttack(z);
  } else if (ok != ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_UNGUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WalkShield2(z);
  }
}

// 0x0802EAA0
// 構えを解くモーション, その間も次の攻撃を受け付け, 終わったら歩きのモーションに戻る
static void Zero_WalkShield2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    GotoSpriteAnimation(z, MOTION(CM042_ZERO_SHIELD_WALK, 1), z->motion.cmdIdx, z->motion.duration);
    ZERO_B4(z)->atkCooltime = 5;
    ZERO_B4(z)->attackState8[2]++;
  }
  ZERO_B4(z)->cannotShield = TRUE;

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WalkAttack(z);
  } else {
    ZERO_B4(z)->atkCooltime--;
    if (ZERO_B4(z)->atkCooltime == 0xFF) {
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
      GotoSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0), z->motion.cmdIdx, z->motion.duration);
    }
  }
}

// シールドは歩きながら投げられないので立ち止まって投げる
static void Zero_WalkShieldThrow(Player* z) {
  z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  Zero_IdleShieldThrow(z);
}

static void Zero_WalkShieldSweep(Player* z) {
  z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  Zero_IdleShieldSweep(z);
}

static void Zero_WalkOrbitShield(Player* z) {
  z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  Zero_IdleOrbitShield(z);
}
