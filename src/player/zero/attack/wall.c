#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "sound.h"
#include "weapon.h"

static void Zero_StartWallAttack(Player*);
static void Zero_TryWallAttack(Player*);
static void Zero_WallAttackNop(Player*);

void Zero_UpdateWallAttack(Player* z) {
  static const PlayerFunc sAttackRoutines[] = {
      [ATTACK_STATE_INIT] = Zero_StartWallAttack,
      [ATTACK_STATE_READY] = Zero_TryWallAttack,
      [ATTACK_STATE_NOP] = Zero_WallAttackNop,
      [ATTACK_STATE_ATTACKING] = Zero_WallAttack,
  };
  (sAttackRoutines[ZERO_B4(z)->attackState8[0]])(z);
}

static void Zero_StartWallAttack(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_READY;
  Zero_TryWallAttack(z);
}

// 攻撃できれば攻撃を始める, できなくても強制する武器 (forceWeapon) があればその武器で始める
static void Zero_TryWallAttack(Player* z) {
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->forceWeapon = 0xFF;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WallAttack(z);
  } else if (ZERO_B4(z)->forceWeapon != 0xFF) {
    ZERO_B4(z)->usingWeapon = ZERO_B4(z)->forceWeapon;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WallAttack(z);
  } else {
    ZERO_B4(z)->forceWeapon |= 0xFF;
  }
}

static void Zero_WallAttackNop(Player* z) {}

static void Zero_WallOnBuster(Player*);
static void Zero_WallOnSaber(Player*);
static void Zero_WallOnRod(Player*);
static void Zero_WallOnShield(Player*);

void Zero_WallAttack(Player* z) {
  static const PlayerFunc sWeaponRoutines[] = {
      [WEAPON_BUSTER] = Zero_WallOnBuster,
      [WEAPON_SABER] = Zero_WallOnSaber,
      [WEAPON_ROD] = Zero_WallOnRod,
      [WEAPON_SHIELD] = Zero_WallOnShield,
  };
  (sWeaponRoutines[ZERO_B4(z)->usingWeapon])(z);
}

static void Zero_WallBuster0(Player*);
static void Zero_WallBuster1(Player*);
static void Zero_WallBuster2(Player*);
static void Zero_WallBuster3(Player*);

// 壁でバスターを撃つ段階 (attackState8[1]) ごとの処理を呼ぶ
static void Zero_WallOnBuster(Player* z) {
  static const PlayerFunc sBusterSteps[] = {
      [BUSTER_SHOOT] = Zero_WallBuster0,
      [BUSTER_MOTION_1] = Zero_WallBuster1,
      [BUSTER_MOTION_2] = Zero_WallBuster2,
      [BUSTER_COOLDOWN] = Zero_WallBuster3,
  };
  (sBusterSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// 壁に張り付いたままバスターを撃つ, 壁と反対の向きへ撃ち, 弾が出せなければやめる
static void Zero_WallBuster0(Player* z) {
  if (Zero_CreateBuster(z, -PIXEL(27), -PIXEL(18), !(z->flags & X_FLIP)) == NULL) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    return;
  }
  SetSpriteAnimation(z, MOTION(CM012_ZERO_BUSTER_WALL, 1));
  ZERO_B4(z)->atkCooltime = 2;
  ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_1;
  Zero_WallBuster1(z);
}

// 撃つモーションの 1 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_WallBuster1(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM012_ZERO_BUSTER_WALL, 1)) {
    GotoSpriteAnimation(z, MOTION(CM012_ZERO_BUSTER_WALL, 1), 0, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM012_ZERO_BUSTER_WALL, 1), 1, 4);
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
  }
}

// 撃つモーションの 2 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_WallBuster2(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM012_ZERO_BUSTER_WALL, 1)) {
    GotoSpriteAnimation(z, MOTION(CM012_ZERO_BUSTER_WALL, 1), 1, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM012_ZERO_BUSTER_WALL, 1), 2, 16);
    ZERO_B4(z)->atkCooltime = 16;
    ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
  }
}

// 0x080305E0
// 撃った後の硬直, 終わったら壁ずりのモーションに戻る, その間も次の攻撃を受け付ける
static void Zero_WallBuster3(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m != MOTION(CM012_ZERO_BUSTER_WALL, 1)) {
    GotoSpriteAnimation(z, MOTION(CM012_ZERO_BUSTER_WALL, 1), 2, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 2, 1);
  }

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WallAttack(z);
  }
}

static void Zero_WallHandleSaberInput(Player*);
static void Zero_WallSaber(Player*);
static void Zero_WallChargeSaber(Player*);

// 壁でセイバーを振っている間はシールドを構えられない, 動けないときはチャージ斬りの続きにする
static void Zero_WallOnSaber(Player* z) {
  static const PlayerFunc sSaberRoutines[] = {
      [WALL_SABER_INPUT] = Zero_WallHandleSaberInput,
      [WALL_SABER_SLASH] = Zero_WallSaber,
      [WALL_SABER_CHARGE] = Zero_WallChargeSaber,
  };
  if (ZERO_B4(z)->chargeSaberCarryOver) {
    ZERO_B4(z)->attackState8[1] = WALL_SABER_CHARGE;
  }

  ZERO_B4(z)->cannotShield = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sSaberRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x080306BC
// チャージしていればチャージ斬り, そうでなければ壁斬り
static void Zero_WallHandleSaberInput(Player* z) {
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
    ZERO_B4(z)->attackState8[1] = WALL_SABER_CHARGE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WallChargeSaber(z);
  } else {
    ZERO_B4(z)->attackState8[1] = WALL_SABER_SLASH;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WallSaber(z);
  }
}

// 0x08030720
// 壁斬り, モーションの 1 コマ目を出し切ったところで斬り, 終わったら壁ずりのモーションに戻る
static void Zero_WallSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM028_ZERO_SABER_WALL, 0));
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM028_ZERO_SABER_WALL, 0));
    if (ZERO_B4(z)->attackState8[2] == 1) {
      if (z->motion.duration < 2) {
        CreateWeaponSaber(z, SABER_WALL);
        ZERO_B4(z)->attackState8[2]++;
      }
    } else if (IsSpriteAnimEnd(z)) {
      GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    }
  }
}

// 壁のチャージ斬り, 振っている間はチャージセイバー中の印を立てる
static void Zero_WallChargeSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM028_ZERO_SABER_WALL, 2));
    CreateWeaponSaber(z, SABER_CHARGE_WALL);
    ZERO_B4(z)->attackState8[2]++;
  } else if (ZERO_B4(z)->chargeSaberCarryOver) {
    GotoSpriteAnimation(z, MOTION(CM028_ZERO_SABER_WALL, 2), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  } else {
    Zero_KeepMotion(z, MOTION(CM028_ZERO_SABER_WALL, 2));
  }

  if (IsSpriteAnimEnd(z)) {
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  } else {
    ZERO_B4(z)->chargeSaber = CHARGE_SABER_WALL;
  }
}

static void Zero_WallHandleRodInput(Player*);
static void Zero_WallRod(Player*);
static void Zero_WallRodNop(Player*);
static void Zero_WallChargeRod(Player*);

// 壁ではロッドを前に突くかチャージして突くだけで, ほかの振り方は使わない
static void Zero_WallOnRod(Player* z) {
  static const PlayerFunc sRodRoutines[] = {
      [ROD_INPUT] = Zero_WallHandleRodInput,
      [ROD_HORIZONTAL_0] = Zero_WallRod,
      [ROD_HORIZONTAL_1] = Zero_WallRodNop,
      [ROD_UP_0] = Zero_WallRodNop,
      [ROD_UP_1] = Zero_WallRodNop,
      [ROD_DOWN_0] = Zero_WallRodNop,
      [ROD_DOWN_1] = Zero_WallRodNop,
      [ROD_CHARGE_HORIZONTAL] = Zero_WallChargeRod,
      [ROD_CHARGE_UP] = Zero_WallRodNop,
      [ROD_CHARGE_DOWN] = Zero_WallRodNop,
      [ROD_RECOIL_JUMP] = Zero_WallRodNop,
  };
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sRodRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x08030870
// チャージしているかアルティメットモードのコマンドならチャージしたロッドを, そうでなければ普通にロッドを突く
static void Zero_WallHandleRodInput(Player* z) {
  u8 charge;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }
  ZERO_B4(z)->rodBufferedInputs = 0;

  if ((ZERO_B4(z)->input.cmdDownForward.step == COMMAND_STEP_DONE) || (charge == FULL_CHARGE)) {
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_HORIZONTAL;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WallChargeRod(z);
  } else {
    ZERO_B4(z)->attackState8[1] = ROD_HORIZONTAL_0;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WallRod(z);
  }
}

// 0x080308E0
// 壁でロッドを前に突く, 振り終わる前でも次の攻撃を受け付ける
static void Zero_WallRod(Player* z) {
  MotionID m;
  ZERO_B4(z)->rodID = ROD_ID_WALL;
  ZERO_B4(z)->rodToggle = 16;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM036_ZERO_ROD_WALL, 0));
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, MOTION(CM036_ZERO_ROD_WALL, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM036_ZERO_ROD_WALL, 0)) {
    GotoSpriteAnimation(z, MOTION(CM036_ZERO_ROD_WALL, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if ((z->motion.cmdIdx >= 6) && Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WallAttack(z);
    return;
  }
  if (IsSpriteAnimEnd(z)) {
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

// 壁では使わない振り方になったら攻撃をやめて壁ずりのモーションに戻る
static void Zero_WallRodNop(Player* z) {
  GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
}

// 0x080309D4
// 壁でチャージしたロッドを前に突く
static void Zero_WallChargeRod(Player* z) {
  MotionID m;

  ZERO_B4(z)->rodID = ROD_ID_WALL_CHARGE;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM061_ZERO_ROD_CHARGE_WALL, 0));
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, MOTION(CM061_ZERO_ROD_CHARGE_WALL, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM061_ZERO_ROD_CHARGE_WALL, 0)) {
    GotoSpriteAnimation(z, MOTION(CM061_ZERO_ROD_CHARGE_WALL, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

static void Zero_WallHandleShieldInput(Player*);
static void Zero_WallShield1(Player*);
static void Zero_WallShield2(Player*);
static void Zero_WallShieldThrow(Player*);
static void Zero_WallShieldSweep(Player*);
static void Zero_WallOrbitShield(Player*);

// 0x08030A60
// 壁でシールドを構えている間はダッシュできない, シールドをどちらの枠にも入れていなければやめる
static void Zero_WallOnShield(Player* z) {
  static const PlayerFunc sShieldRoutines[] = {
      [SHIELD_INPUT] = Zero_WallHandleShieldInput,
      [SHIELD_GUARD] = Zero_WallShield1,
      [SHIELD_UNGUARD] = Zero_WallShield2,
      [SHIELD_THROW] = Zero_WallShieldThrow,
      [SHIELD_SWEEP] = Zero_WallShieldSweep,
      [SHIELD_ORBIT] = Zero_WallOrbitShield,
  };
  if ((ZERO_B4(z)->status.weapons[0] != WEAPON_SHIELD) && (ZERO_B4(z)->status.weapons[1] != WEAPON_SHIELD)) {
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    return;
  }

  ZERO_B4(z)->cannotDash = TRUE;
  (sShieldRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x08030AB8
// 壁でシールドの入力を見て, チャージやコマンドと EX スキルでシールドの使い方を決める
static void Zero_WallHandleShieldInput(Player* z) {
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
      Zero_WallOrbitShield(z);
    } else if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SWEEP)) >> EXSKILL_ID_SWEEP) {
      ZERO_B4(z)->attackState8[1] = SHIELD_SWEEP;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_WallShieldSweep(z);
    } else {
      ZERO_B4(z)->attackState8[1] = SHIELD_THROW;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_WallShieldThrow(z);
    }
  } else if (Zero_IsAttackOK(z, NULL) == ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_GUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WallShield1(z);
  } else {
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 壁でシールドを構える, 構えている間にほかの武器で攻撃したらそちらへ, ボタンを離したら構えを解く
static void Zero_WallShield1(Player* z) {
  u8 ok;
  MotionID m;

  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_WALL;
  m = MOTION_VALUE(z);
  if (m != MOTION(CM045_ZERO_SHIELD_WALL, 0)) {
    SetSpriteAnimation(z, MOTION(CM045_ZERO_SHIELD_WALL, 0));
  }

  if (ZERO_B4(z)->attackState8[2] == 0) {
    CreateWeaponShieldGuard(z, SHIELD_GUARD_WALL);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  ok = Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon);
  if (ok == ATTACK_INPUT_PRESSED) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WallAttack(z);
  } else if (ok != ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_UNGUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_WallShield2(z);
  }
}

// 構えを解くモーション, その間も次の攻撃を受け付け, 終わったら壁ずりのモーションに戻る
static void Zero_WallShield2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM045_ZERO_SHIELD_WALL, 2));
    ZERO_B4(z)->attackState8[2]++;
  }
  ZERO_B4(z)->cannotShield = TRUE;

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_WallAttack(z);
  } else if (IsSpriteAnimEnd(z)) {
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 壁でチャージしたシールドを投げる
static void Zero_WallShieldThrow(Player* z) {
  MotionID m;

  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_WALL;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_NORMAL);
    ZERO_B4(z)->attackState8[2]++;
  }

  Zero_KeepMotion(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0)) {
    GotoSpriteAnimation(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 壁で EX スキルのクロールシールドを投げる
static void Zero_WallShieldSweep(Player* z) {
  MotionID m;

  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_WALL;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_SWEEP);
    ZERO_B4(z)->attackState8[2]++;
  }

  Zero_KeepMotion(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0)) {
    GotoSpriteAnimation(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 壁で EX スキルのサーキュラシールドを投げる
static void Zero_WallOrbitShield(Player* z) {
  MotionID m;

  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_WALL;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_ORBIT);
    ZERO_B4(z)->attackState8[2]++;
  }

  Zero_KeepMotion(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0)) {
    GotoSpriteAnimation(z, MOTION(CM046_ZERO_SHIELD_THROW_WALL, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 4, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}
