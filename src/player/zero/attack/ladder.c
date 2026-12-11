#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

static void Zero_StartLadderAttack(Player*);
static void Zero_TryLadderAttack(Player*);
static void Zero_LadderAttackNop(Player*);

void Zero_UpdateLadderAttack(Player* z) {
  static const PlayerFunc sAttackRoutines[] = {
      [ATTACK_STATE_INIT] = Zero_StartLadderAttack,
      [ATTACK_STATE_READY] = Zero_TryLadderAttack,
      [ATTACK_STATE_NOP] = Zero_LadderAttackNop,
      [ATTACK_STATE_ATTACKING] = Zero_LadderAttack,
  };
  (sAttackRoutines[ZERO_B4(z)->attackState8[0]])(z);
}

static void Zero_StartLadderAttack(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_READY;
  Zero_TryLadderAttack(z);
}

// 攻撃できれば攻撃を始める, できなくても強制する武器 (forceWeapon) があればその武器で始める
static void Zero_TryLadderAttack(Player* z) {
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->forceWeapon = 0xFF;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_LadderAttack(z);
  } else if (ZERO_B4(z)->forceWeapon != 0xFF) {
    ZERO_B4(z)->usingWeapon = ZERO_B4(z)->forceWeapon;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_LadderAttack(z);
  } else {
    ZERO_B4(z)->forceWeapon |= 0xFF;
  }
}

static void Zero_LadderAttackNop(Player* z) {}

static void Zero_LadderOnBuster(Player*);
static void Zero_LadderOnSaber(Player*);
static void Zero_LadderOnRod(Player*);
static void Zero_LadderOnShield(Player*);

void Zero_LadderAttack(Player* z) {
  static const PlayerFunc sWeaponRoutines[] = {
      [WEAPON_BUSTER] = Zero_LadderOnBuster,
      [WEAPON_SABER] = Zero_LadderOnSaber,
      [WEAPON_ROD] = Zero_LadderOnRod,
      [WEAPON_SHIELD] = Zero_LadderOnShield,
  };
  (sWeaponRoutines[ZERO_B4(z)->usingWeapon])(z);
}

static void Zero_LadderBuster0(Player*);
static void Zero_LadderBuster1(Player*);
static void Zero_LadderBuster2(Player*);
static void Zero_LadderBuster3(Player*);

// はしごでバスターを撃つ段階 (attackState8[1]) ごとの処理を呼ぶ
static void Zero_LadderOnBuster(Player* z) {
  static const PlayerFunc sBusterSteps[] = {
      [BUSTER_SHOOT] = Zero_LadderBuster0,
      [BUSTER_MOTION_1] = Zero_LadderBuster1,
      [BUSTER_MOTION_2] = Zero_LadderBuster2,
      [BUSTER_COOLDOWN] = Zero_LadderBuster3,
  };
  (sBusterSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x08030F94
// はしごでバスターを撃つ, 押している方を向いて撃ち, 弾が出せなければ向きを戻してやめる
static void Zero_LadderBuster0(Player* z) {
  s32 y = z->pos.y;
  const bool8 xflip = (z->flags & X_FLIP) != 0;
  if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    SET_FACING_2(z, TRUE);
  }
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    SET_FACING_2(z, FALSE);
  }
  if (Zero_CreateBuster(z, -PIXEL(27), -PIXEL(17), (z->flags & X_FLIP) != 0) == NULL) {
    SET_FACING_2(z, xflip);
    z->pos.y = y;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    return;
  }
  SetSpriteAnimation(z, MOTION(CM013_ZERO_BUSTER_LADDER, 1));
  ZERO_B4(z)->atkCooltime = 2;
  ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_1;
  Zero_LadderBuster1(z);
}

// 撃つモーションの 1 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_LadderBuster1(Player* z) {
  MotionID m;

  ZERO_B4(z)->cannotMove = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM013_ZERO_BUSTER_LADDER, 1)) {
    GotoSpriteAnimation(z, MOTION(CM013_ZERO_BUSTER_LADDER, 1), 0, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM013_ZERO_BUSTER_LADDER, 1), 1, 4);
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
  }
}

// 撃つモーションの 2 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_LadderBuster2(Player* z) {
  MotionID m;

  ZERO_B4(z)->cannotMove = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM013_ZERO_BUSTER_LADDER, 1)) {
    GotoSpriteAnimation(z, MOTION(CM013_ZERO_BUSTER_LADDER, 1), 1, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM013_ZERO_BUSTER_LADDER, 1), 2, 16);
    ZERO_B4(z)->atkCooltime = 16;
    ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
  }
}

// 0x08031170
// 撃った後の硬直, 終わったらはしごの姿勢に戻る, その間も次の攻撃を受け付ける
static void Zero_LadderBuster3(Player* z) {
  MotionID m;

  ZERO_B4(z)->cannotMove = TRUE;

  m = MOTION_VALUE(z);
  if (m != MOTION(CM013_ZERO_BUSTER_LADDER, 1)) {
    GotoSpriteAnimation(z, MOTION(CM013_ZERO_BUSTER_LADDER, 1), 2, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
  }

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_LadderAttack(z);
  }
}

static void Zero_LadderHandleSaberInput(Player*);
static void Zero_LadderSaber(Player*);
static void Zero_LadderChargeSaber(Player*);

// はしごでセイバーを振っている間は動けず, シールドも構えられない, 動けないときはチャージ斬りの続きにする
static void Zero_LadderOnSaber(Player* z) {
  static const PlayerFunc sSaberRoutines[] = {
      [LADDER_SABER_INPUT] = Zero_LadderHandleSaberInput,
      [LADDER_SABER_SLASH] = Zero_LadderSaber,
      [LADDER_SABER_CHARGE] = Zero_LadderChargeSaber,
  };
  if (ZERO_B4(z)->chargeSaberCarryOver) {
    ZERO_B4(z)->attackState8[1] = LADDER_SABER_CHARGE;
  }

  ZERO_B4(z)->cannotShield = TRUE;
  ZERO_B4(z)->cannotMove = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sSaberRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x08031298
static void Zero_LadderHandleSaberInput(Player* z) {
  u8 charge;

  if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    SET_FACING_2(z, TRUE);
  }
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    SET_FACING_2(z, FALSE);
  }

  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }
  if (ZERO_B4(z)->input.cmdForwardDown.step == COMMAND_STEP_DONE) {
    SET_FACING_2(z, ZERO_B4(z)->input.cmdForwardDown.isDirRight);
    charge = FULL_CHARGE;
  }

  if (charge == FULL_CHARGE) {
    ZERO_B4(z)->attackState8[1] = LADDER_SABER_CHARGE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderChargeSaber(z);
  } else {
    ZERO_B4(z)->attackState8[1] = LADDER_SABER_SLASH;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderSaber(z);
  }
}

// 0x0803139C
// はしご斬り, モーションの 1 コマ目を出し切ったところで斬り, 終わったらはしごの姿勢に戻る
static void Zero_LadderSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM029_ZERO_SABER_LADDER, 0));
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM029_ZERO_SABER_LADDER, 0));
    if (ZERO_B4(z)->attackState8[2] == 1) {
      if (z->motion.duration < 2) {
        CreateWeaponSaber(z, SABER_LADDER);
        ZERO_B4(z)->attackState8[2]++;
      }
    } else if (IsSpriteAnimEnd(z)) {
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
      if (z->mode[2] == LADDER_UP) {
        if (z->mode[3] == LADDER_UP_STEP_2) {
          GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
        } else {
          SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
        }
      } else {
        if (z->mode[3] == LADDER_DOWN_STEP_3) {
          GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
        } else {
          GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
        }
      }
    }
  }
}

// 0x0803144C
// はしごのチャージ斬り, 振っている間はチャージセイバー中の印を立て, 終わったらはしごの姿勢に戻る
static void Zero_LadderChargeSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM029_ZERO_SABER_LADDER, 1));
    CreateWeaponSaber(z, SABER_CHARGE_LADDER);
    ZERO_B4(z)->attackState8[2]++;
  } else if (ZERO_B4(z)->chargeSaberCarryOver) {
    GotoSpriteAnimation(z, MOTION(CM029_ZERO_SABER_LADDER, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  } else {
    Zero_KeepMotion(z, MOTION(CM029_ZERO_SABER_LADDER, 1));
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
  } else {
    ZERO_B4(z)->chargeSaber = CHARGE_SABER_LADDER;
  }
}

static void Zero_LadderHandleRodInput(Player*);
static void Zero_LadderRod(Player*);
static void Zero_LadderRodFail(Player*);
static void Zero_LadderChargeRod(Player*);

// はしごではロッドを前に突くかチャージして突くだけで, ほかの振り方は使わない
static void Zero_LadderOnRod(Player* z) {
  static const PlayerFunc sRodRoutines[] = {
      [ROD_INPUT] = Zero_LadderHandleRodInput,
      [ROD_HORIZONTAL_0] = Zero_LadderRod,
      [ROD_HORIZONTAL_1] = Zero_LadderRodFail,
      [ROD_UP_0] = Zero_LadderRodFail,
      [ROD_UP_1] = Zero_LadderRodFail,
      [ROD_DOWN_0] = Zero_LadderRodFail,
      [ROD_DOWN_1] = Zero_LadderRodFail,
      [ROD_CHARGE_HORIZONTAL] = Zero_LadderChargeRod,
      [ROD_CHARGE_UP] = Zero_LadderRodFail,
      [ROD_CHARGE_DOWN] = Zero_LadderRodFail,
      [ROD_RECOIL_JUMP] = Zero_LadderRodFail,
  };
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  ZERO_B4(z)->cannotMove = TRUE;

  (sRodRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x08031578
// 押している方を向き, チャージしているかアルティメットモードのコマンドならチャージしたロッドを, そうでなければ普通にロッドを突く
static void Zero_LadderHandleRodInput(Player* z) {
  u8 charge;
  if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    SET_FACING_2(z, TRUE);
  }
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    SET_FACING_2(z, FALSE);
  }

  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }
  ZERO_B4(z)->rodBufferedInputs = 0;

  if (ZERO_B4(z)->input.cmdDownForward.step == COMMAND_STEP_DONE) {
    SET_FACING_2(z, ZERO_B4(z)->input.cmdDownForward.isDirRight);
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_HORIZONTAL;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderChargeRod(z);
  } else if (charge == FULL_CHARGE) {
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_HORIZONTAL;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderChargeRod(z);
  } else {
    ZERO_B4(z)->attackState8[1] = ROD_HORIZONTAL_0;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderRod(z);
  }
}

// 0x08031698
// はしごでのリコイルロッド, 振りの後半なら次の攻撃につなげる
static void Zero_LadderRod(Player* z) {
  MotionID m;

  ZERO_B4(z)->rodID = ROD_ID_LADDER;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM037_ZERO_ROD_LADDER, 0));
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, MOTION(CM037_ZERO_ROD_LADDER, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM037_ZERO_ROD_LADDER, 0)) {
    GotoSpriteAnimation(z, MOTION(CM037_ZERO_ROD_LADDER, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if ((z->motion.cmdIdx >= 6) && Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_LadderAttack(z);
    return;
  }
  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

// はしごでは使わない振り方になったら攻撃をやめてはしごの姿勢に戻る
static void Zero_LadderRodFail(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  if (z->mode[2] == LADDER_UP) {
    if (z->mode[3] == LADDER_UP_STEP_2) {
      GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
    } else {
      SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
    }
  } else {
    if (z->mode[3] == LADDER_DOWN_STEP_3) {
      GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
    }
  }
}

// はしごでのチャージリコイルロッド, モーションが終わるとはしごの姿勢に戻る
static void Zero_LadderChargeRod(Player* z) {
  MotionID m;

  ZERO_B4(z)->rodID = ROD_ID_LADDER_CHARGE;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM062_ZERO_ROD_CHARGE_LADDER, 0));
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, MOTION(CM062_ZERO_ROD_CHARGE_LADDER, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM062_ZERO_ROD_CHARGE_LADDER, 0)) {
    GotoSpriteAnimation(z, MOTION(CM062_ZERO_ROD_CHARGE_LADDER, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

static void Zero_LadderHandleShieldInput(Player*);
static void Zero_LadderShield1(Player*);
static void Zero_LadderShield2(Player*);
static void Zero_LadderShieldThrow(Player*);
static void Zero_LadderShieldSweep(Player*);
static void Zero_LadderOrbitShield(Player*);

// はしごでシールドを使う, シールドを装備していなければはしごの姿勢に戻る
static void Zero_LadderOnShield(Player* z) {
  static const PlayerFunc sShieldRoutines[] = {
      [SHIELD_INPUT] = Zero_LadderHandleShieldInput,
      [SHIELD_GUARD] = Zero_LadderShield1,
      [SHIELD_UNGUARD] = Zero_LadderShield2,
      [SHIELD_THROW] = Zero_LadderShieldThrow,
      [SHIELD_SWEEP] = Zero_LadderShieldSweep,
      [SHIELD_ORBIT] = Zero_LadderOrbitShield,
  };
  if ((ZERO_B4(z)->status.weapons[0] != WEAPON_SHIELD) && (ZERO_B4(z)->status.weapons[1] != WEAPON_SHIELD)) {
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    return;
  }

  ZERO_B4(z)->cannotMove = TRUE;
  ZERO_B4(z)->cannotDash = TRUE;

  // はしごではシールドを構えたまま左右に向きを変えられる
  if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    SET_FACING_2(z, TRUE);
  }
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    SET_FACING_2(z, FALSE);
  }
  (sShieldRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x080319B8
// はしごでシールドの入力を見て, チャージやコマンドと EX スキルでシールドの使い方を決める
static void Zero_LadderHandleShieldInput(Player* z) {
  u8 charge;
  bool8 orbitCmd = FALSE;

  // シールドのボタンを押したままのあいだはチャージしたシールドを投げない
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SHIELD) {
    charge = Zero_GetWeaponCharge(z, FALSE);
    if (ZERO_B4(z)->input.pad & PAD_MAIN) {
      charge = NO_CHARGE;
    } else {
      CHECK_SHIELD_COMMAND_TURN(z, charge, orbitCmd);
    }
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
    if (ZERO_B4(z)->input.pad & PAD_SUB) {
      charge = NO_CHARGE;
    } else {
      CHECK_SHIELD_COMMAND_TURN(z, charge, orbitCmd);
    }
  }

  // チャージしていれば EX スキルに応じて投げ方を変え, そうでなければ構える
  if (charge == FULL_CHARGE) {
    if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_ORBIT)) && ((ZERO_B4(z)->input.pad & PAD_DOWN) || orbitCmd)) {
      ZERO_B4(z)->attackState8[1] = SHIELD_ORBIT;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_LadderOrbitShield(z);
    } else if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SWEEP)) >> EXSKILL_ID_SWEEP) {
      ZERO_B4(z)->attackState8[1] = SHIELD_SWEEP;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_LadderShieldSweep(z);
    } else {
      ZERO_B4(z)->attackState8[1] = SHIELD_THROW;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_LadderShieldThrow(z);
    }
  } else if (Zero_IsAttackOK(z, NULL) == ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_GUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderShield1(z);
  } else {
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// はしごでシールドを構える, 構えている間にほかの武器で攻撃したらそちらへ, ボタンを離したら構えを解く
static void Zero_LadderShield1(Player* z) {
  MotionID m;
  u8 ok;
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_LADDER;

  m = MOTION_VALUE(z);
  if (m != MOTION(CM047_ZERO_SHIELD_LADDER, 0)) {
    SetSpriteAnimation(z, MOTION(CM047_ZERO_SHIELD_LADDER, 0));
  }

  if (ZERO_B4(z)->attackState8[2] == 0) {
    CreateWeaponShieldGuard(z, SHIELD_GUARD_LADDER);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  ok = Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon);
  if (ok == ATTACK_INPUT_PRESSED) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_LadderAttack(z);
  } else if (ok != ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_UNGUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_LadderShield2(z);
  }
}

// 構えを解くモーション, その間も次の攻撃を受け付け, 終わったらはしごの姿勢に戻る
static void Zero_LadderShield2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM047_ZERO_SHIELD_LADDER, 2));
    ZERO_B4(z)->attackState8[2]++;
  }
  ZERO_B4(z)->cannotShield = TRUE;

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_LadderAttack(z);
  } else if (IsSpriteAnimEnd(z)) {
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// はしごでチャージしたシールドを投げる
static void Zero_LadderShieldThrow(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_LADDER;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_NORMAL);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0));

  m = MOTION_VALUE(z);
  if (m != MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0)) {
    GotoSpriteAnimation(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// はしごで EX スキルのクロールシールドを投げる
static void Zero_LadderShieldSweep(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_LADDER;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_SWEEP);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0));

  m = MOTION_VALUE(z);
  if (m != MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0)) {
    GotoSpriteAnimation(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// はしごで EX スキルのサーキュラシールドを投げる
static void Zero_LadderOrbitShield(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_LADDER;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_ORBIT);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0));

  m = MOTION_VALUE(z);
  if (m != MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0)) {
    GotoSpriteAnimation(z, MOTION(CM048_ZERO_SHIELD_THROW_LADDER, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (z->mode[2] == LADDER_UP) {
      if (z->mode[3] == LADDER_UP_STEP_2) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2), 1, 1);
      } else {
        SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
      }
    } else {
      if (z->mode[3] == LADDER_DOWN_STEP_3) {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5), 1, 1);
      } else {
        GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), 4, 1);
      }
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}
