#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

static void Zero_StartAirAttack(Player*);
static void Zero_TryAirAttack(Player*);
static void Zero_AirAttackNop(Player*);

void Zero_UpdateAirAttack(Player* z) {
  static const PlayerFunc sAttackRoutines[] = {
      [ATTACK_STATE_INIT] = Zero_StartAirAttack,
      [ATTACK_STATE_READY] = Zero_TryAirAttack,
      [ATTACK_STATE_NOP] = Zero_AirAttackNop,
      [ATTACK_STATE_ATTACKING] = Zero_AirAttack,
  };
  (sAttackRoutines[ZERO_B4(z)->attackState8[0]])(z);
}

// 0x0802F3C4
static void Zero_StartAirAttack(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_READY;
  Zero_TryAirAttack(z);
}

// 攻撃できれば攻撃を始める, できなくても強制する武器 (forceWeapon) があればその武器で始める
// 0x0802F3D8
static void Zero_TryAirAttack(Player* z) {
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->forceWeapon = 0xFF;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_AirAttack(z);
  } else if (ZERO_B4(z)->forceWeapon != 0xFF) {
    ZERO_B4(z)->usingWeapon = ZERO_B4(z)->forceWeapon;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_AirAttack(z);
  } else {
    ZERO_B4(z)->forceWeapon |= 0xFF;
  }
}

static void Zero_AirAttackNop(Player* z) {}

static void Zero_AirOnBuster(Player*);
static void Zero_AirOnSaber(Player*);
static void Zero_AirOnRod(Player*);
static void Zero_AirOnShield(Player*);

void Zero_AirAttack(Player* z) {
  static const PlayerFunc sWeaponRoutines[] = {
      [WEAPON_BUSTER] = Zero_AirOnBuster,
      [WEAPON_SABER] = Zero_AirOnSaber,
      [WEAPON_ROD] = Zero_AirOnRod,
      [WEAPON_SHIELD] = Zero_AirOnShield,
  };
  (sWeaponRoutines[ZERO_B4(z)->usingWeapon])(z);
}

static void Zero_AirBuster0(Player*);
static void Zero_AirBuster1(Player*);
static void Zero_AirBuster2(Player*);
static void Zero_AirBuster3(Player*);

// 0x0802F470
// 空中でバスターを撃つ段階 (attackState8[1]) ごとの処理を呼ぶ
static void Zero_AirOnBuster(Player* z) {
  static const PlayerFunc sBusterSteps[] = {
      [BUSTER_SHOOT] = Zero_AirBuster0,
      [BUSTER_MOTION_1] = Zero_AirBuster1,
      [BUSTER_MOTION_2] = Zero_AirBuster2,
      [BUSTER_COOLDOWN] = Zero_AirBuster3,
  };
  (sBusterSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// 空中でバスターを撃つ, 弾が出せなければやめる
static void Zero_AirBuster0(Player* z) {
  Weapon* w = Zero_CreateBuster(z, -PIXEL(30), -PIXEL(22), (z->flags & X_FLIP) != 0);
  if (w == NULL) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  } else {
    SetSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 1));
    ZERO_B4(z)->atkCooltime = 2;
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_1;
    Zero_AirBuster1(z);
  }
}

// 撃つモーションの 1 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_AirBuster1(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM011_ZERO_BUSTER_AIR, 1)) {
    GotoSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 1), 0, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 1), 1, 4);
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
  }
}

// 撃つモーションの 2 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_AirBuster2(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM011_ZERO_BUSTER_AIR, 1)) {
    GotoSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 1), 1, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 1), 2, 4);
    ZERO_B4(z)->atkCooltime = 16;
    ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
  }
}

// 0x0802F5E0
// 撃った後の硬直, 終わったら上昇中か落下中の空中のモーションに戻る, その間も次の攻撃を受け付ける
static void Zero_AirBuster3(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m != MOTION(CM011_ZERO_BUSTER_AIR, 1)) {
    GotoSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 1), 2, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
  }

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_AirAttack(z);
  }
}

static void Zero_AirHandleSaberInput(Player*);
static void Zero_AirSaber(Player*);
void Zero_AirSaberHold(Player* z);
static void Zero_AirSaberEnd(Player*);
static void Zero_AirChargeSaber(Player*);
static void Zero_AirSplitHeavens(Player*);
static void Zero_AirRollingSaber(Player*);
static void Zero_AirSaberSmash(Player*);

// 0x0802F67C
// 空中でセイバーを振っている間はシールドを構えられない, 動けないときはチャージ斬りの続きにする
static void Zero_AirOnSaber(Player* z) {
  static const PlayerFunc sSaberRoutines[] = {
      [AIR_SABER_INPUT] = Zero_AirHandleSaberInput,
      [AIR_SABER_SLASH] = Zero_AirSaber,
      [AIR_SABER_HOLD] = Zero_AirSaberHold,
      [AIR_SABER_END] = Zero_AirSaberEnd,
      [AIR_SABER_CHARGE] = Zero_AirChargeSaber,
      [AIR_SABER_SPLIT_HEAVENS] = Zero_AirSplitHeavens,
      [AIR_SABER_ROLLING] = Zero_AirRollingSaber,
      [AIR_SABER_SMASH] = Zero_AirSaberSmash,
  };
  if (ZERO_B4(z)->chargeSaberCarryOver) {
    ZERO_B4(z)->attackState8[1] = AIR_SABER_CHARGE;
  }

  ZERO_B4(z)->cannotShield = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sSaberRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x0802F6D4
// チャージしていればチャージ斬り, 上を押してマルサスを使っていれば回転斬り, 下を押して落砕牙を持っていれば落砕牙, それ以外は空中斬り
static void Zero_AirHandleSaberInput(Player* z) {
  u8 charge;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }
  if (ZERO_B4(z)->input.cmdForwardDown.step == COMMAND_STEP_DONE) charge = FULL_CHARGE;

  if (charge == FULL_CHARGE) {
    ZERO_B4(z)->attackState8[1] = AIR_SABER_CHARGE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirChargeSaber(z);
  } else if ((ZERO_B4(z)->input.pad & PAD_UP) && Zero_IsElfUsed(z, ELF_MALTHAS)) {
    ZERO_B4(z)->attackState8[1] = AIR_SABER_ROLLING;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirRollingSaber(z);
  } else if ((ZERO_B4(z)->input.pad & PAD_DOWN) && (ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SMASH))) {
    ZERO_B4(z)->attackState8[1] = AIR_SABER_SMASH;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirSaberSmash(z);
  } else {
    ZERO_B4(z)->attackState8[1] = AIR_SABER_SLASH;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirSaber(z);
  }
}

// 空中斬り, 振り終わりのコマで下を押していれば斬った姿勢を保ち, そうでなければ斬り終わりへ
static void Zero_AirSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM025_ZERO_SABER_AIR, 0));
    CreateWeaponSaber(z, SABER_AIR);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM025_ZERO_SABER_AIR, 0));
    if ((z->motion.cmdIdx == 5) && (z->motion.duration < 2)) {
      if (ZERO_B4(z)->input.pad & PAD_DOWN) {
        ZERO_B4(z)->attackState8[1] = AIR_SABER_HOLD;
      } else {
        ZERO_B4(z)->attackState8[1] = AIR_SABER_END;
      }
      ZERO_B4(z)->attackState8[2] = 0;
    }
  }
}

// ジャンプ下入れセイバー, 下を押している間は斬った姿勢を保ち, 離したら斬り終わりへ
void Zero_AirSaberHold(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    GotoSpriteAnimation(z, MOTION(CM025_ZERO_SABER_AIR, 0), 7, 1);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM025_ZERO_SABER_AIR, 0));
  if (!(ZERO_B4(z)->input.pad & PAD_DOWN)) {
    ZERO_B4(z)->attackState8[1] = AIR_SABER_END;
    ZERO_B4(z)->attackState8[2] = 0;
  }
}

// 斬り終わり, モーションが終わったら上昇中か落下中の空中のモーションに戻る
static void Zero_AirSaberEnd(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM025_ZERO_SABER_AIR, 1));
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM025_ZERO_SABER_AIR, 1));
  }

  if (IsSpriteAnimEnd(z)) {
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 0x0802F8E0
// 空中のチャージ斬り, 振っている間はチャージセイバー中の印を立て, 振り終わったら下を押していれば斬った姿勢を保つ
static void Zero_AirChargeSaber(Player* z) {
  bool32 done = FALSE;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM025_ZERO_SABER_AIR, 2));
    CreateWeaponSaber(z, SABER_CHARGE_AIR);
    ZERO_B4(z)->attackState8[2]++;
  } else if (ZERO_B4(z)->chargeSaberCarryOver) {
    if (ZERO_B4(z)->motionCmdIdx < 8) {
      GotoSpriteAnimation(z, MOTION(CM025_ZERO_SABER_AIR, 2), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
    } else {
      done = TRUE;
    }
  } else {
    Zero_KeepMotion(z, MOTION(CM025_ZERO_SABER_AIR, 2));
  }

  if (IsSpriteAnimEnd(z) || done) {
    if (ZERO_B4(z)->input.pad & PAD_DOWN) {
      ZERO_B4(z)->attackState8[1] = AIR_SABER_HOLD;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_AirSaberHold(z);
    } else {
      ZERO_B4(z)->attackState8[1] = AIR_SABER_END;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_AirSaberEnd(z);
    }
  } else {
    ZERO_B4(z)->chargeSaber = CHARGE_SABER_AIR;
  }
}

// 0x0802F9B0
// 龍炎刃で跳び上がりながら斬り, 落ち始めたら振り終わりのモーションにする
static void Zero_AirSplitHeavens(Player* z) {
  switch (ZERO_B4(z)->attackState8[2]) {
    case 0: {
      SetSpriteAnimation(z, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 1));
      if (ZERO_B4(z)->status.element == ELEMENT_FLAME) {
        CreateWeaponSaber(z, SABER_TENRETUJIN_FIRE_2);
      } else {
        CreateWeaponSaber(z, SABER_TENRETUJIN_2);
      }
      ZERO_B4(z)->attackState8[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Zero_KeepMotion(z, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 1));
      if (z->mode[2] != AIR_FALL) {
        break;
      }
      ZERO_B4(z)->attackState8[2]++;
      FALLTHROUGH;
    }
    case 2: {
      SetSpriteAnimation(z, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 2));
      ZERO_B4(z)->attackState8[2]++;
      FALLTHROUGH;
    }
    case 3: {
      Zero_KeepMotion(z, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 2));
      if (IsSpriteAnimEnd(z)) {
        if (z->mode[2] == AIR_RISE) {
          GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
        } else {
          GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
        }
        ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
      }
      break;
    }
    default: {
      break;
    }
  }
}

// マルサスの回転斬り, 回り終わったら下を押していれば斬った姿勢を保ち, そうでなければ斬り終わりへ
static void Zero_AirRollingSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM026_ZERO_SABER_AIR_ROLLING, 0));
    CreateWeaponSaber(z, SABER_AIR_ROLLING);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM026_ZERO_SABER_AIR_ROLLING, 0));
    if (IsSpriteAnimEnd(z)) {
      if (ZERO_B4(z)->input.pad & PAD_DOWN) {
        ZERO_B4(z)->attackState8[1] = AIR_SABER_HOLD;
        ZERO_B4(z)->attackState8[2] = 0;
        Zero_AirSaberHold(z);
      } else {
        ZERO_B4(z)->attackState8[1] = AIR_SABER_END;
        ZERO_B4(z)->attackState8[2] = 0;
      }
    }
  }
}

// 落砕牙, 真下へ速く落ちながら斬る, 雷属性なら電撃の攻撃にする
static void Zero_AirSaberSmash(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM027_ZERO_SABER_SMASH, 0));
    if (ZERO_B4(z)->status.element == ELEMENT_THUNDER) {
      CreateWeaponSaber(z, SABER_SMASH_ELEC);
    } else {
      CreateWeaponSaber(z, SABER_SMASH);
    }
    z->mode[2] = AIR_FALL;
    z->mode[3] = JUMP_FALL_STEP_2;
    if (VELOCITY(z)->y < PIXEL(2)) {
      VELOCITY(z)->y = PIXEL(2);
    }
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM027_ZERO_SABER_SMASH, 0));
  }
}

static void Zero_AirHandleRodInput(Player*);
static void Zero_AirRodHorizontal(Player*);
static void Zero_AirRodUp(Player*);
static void Zero_AirRodDown(Player*);
static void Zero_AirRodEnd(Player*);
static void Zero_AirRodChargeHorizontal(Player*);
static void Zero_AirRodChargeUp(Player*);
static void Zero_AirRodChargeDown(Player*);
static void Zero_AirRecoilJump(Player*);

// 0x0802FB54
// 空中では続けて振らないので, 2 振り目の段階は振り終わりとして扱う
static void Zero_AirOnRod(Player* z) {
  static const PlayerFunc sRodRoutines[] = {
      [ROD_INPUT] = Zero_AirHandleRodInput,
      [ROD_HORIZONTAL_0] = Zero_AirRodHorizontal,
      [ROD_HORIZONTAL_1] = Zero_AirRodEnd,
      [ROD_UP_0] = Zero_AirRodUp,
      [ROD_UP_1] = Zero_AirRodEnd,
      [ROD_DOWN_0] = Zero_AirRodDown,
      [ROD_DOWN_1] = Zero_AirRodEnd,
      [ROD_CHARGE_HORIZONTAL] = Zero_AirRodChargeHorizontal,
      [ROD_CHARGE_UP] = Zero_AirRodChargeUp,
      [ROD_CHARGE_DOWN] = Zero_AirRodChargeDown,
      [ROD_RECOIL_JUMP] = Zero_AirRecoilJump,
  };
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sRodRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 空中のリコイルロッドの入力を見て, チャージの有無とコマンドや十字キーの向きで振り方を決める
static void Zero_AirHandleRodInput(Player* z) {
  u8 charge;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }
  ZERO_B4(z)->rodBufferedInputs = 0;

  // アルティメットモードのコマンド (↓→, →↑, →↓) ならその向きのチャージリコイルロッド
  if (ZERO_B4(z)->input.cmdDownForward.step == COMMAND_STEP_DONE) {
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_HORIZONTAL;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirRodChargeHorizontal(z);
  } else if (ZERO_B4(z)->input.cmdForwardUp.step == COMMAND_STEP_DONE) {
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_UP;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirRodChargeUp(z);
  } else if (ZERO_B4(z)->input.cmdForwardDown.step == COMMAND_STEP_DONE) {
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_DOWN;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirRodChargeDown(z);
  } else if (charge == FULL_CHARGE) {
    // ↑ と ↓ で突く向きを変える
    ZERO_B4(z)->attackState8[2] = 0;
    if (ZERO_B4(z)->input.pad & PAD_UP) {
      ZERO_B4(z)->attackState8[1] = ROD_CHARGE_UP;
      Zero_AirRodChargeUp(z);
    } else if (ZERO_B4(z)->input.pad & PAD_DOWN) {
      ZERO_B4(z)->attackState8[1] = ROD_CHARGE_DOWN;
      Zero_AirRodChargeDown(z);
    } else {
      ZERO_B4(z)->attackState8[1] = ROD_CHARGE_HORIZONTAL;
      Zero_AirRodChargeHorizontal(z);
    }
  } else {
    ZERO_B4(z)->attackState8[2] = 0;
    if (ZERO_B4(z)->input.pad & PAD_UP) {
      ZERO_B4(z)->attackState8[1] = ROD_UP_0;
      Zero_AirRodUp(z);
    } else if (ZERO_B4(z)->input.pad & PAD_DOWN) {
      ZERO_B4(z)->attackState8[1] = ROD_DOWN_0;
      Zero_AirRodDown(z);
    } else {
      ZERO_B4(z)->attackState8[1] = ROD_HORIZONTAL_0;
      Zero_AirRodHorizontal(z);
    }
  }
}

static void Zero_AirRodHorizontal(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_AIR_HORIZONTAL;
  Zero_AirSwingRod(z, MOTION(CM033_ZERO_ROD_AIR, 0));
}

static void Zero_AirRodUp(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_AIR_UP;
  Zero_AirSwingRod(z, MOTION(CM034_ZERO_ROD_UP_AIR, 0));
}

static void Zero_AirRodDown(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_AIR_DOWN;
  Zero_AirSwingRod(z, MOTION(CM035_ZERO_ROD_DOWN_AIR, 0));
}

// 振り終わり, 上昇中か落下中の空中のモーションに戻って攻撃をやめる
static void Zero_AirRodEnd(Player* z) {
  if (z->mode[2] == AIR_RISE) {
    GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
  } else {
    GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
  }
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
}

static void Zero_AirRodChargeHorizontal(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_AIR_CHARGE_HORIZONTAL;
  Zero_AirChargeRod(z, MOTION(CM058_ZERO_ROD_CHARGE_AIR, 0));
}

static void Zero_AirRodChargeUp(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_AIR_CHARGE_UP;
  Zero_AirChargeRod(z, MOTION(CM059_ZERO_ROD_CHARGE_UP_AIR, 0));
}

// チャージしたロッドを下に突く, 地形や敵に当たったらリコイルジャンプで跳び上がる
static void Zero_AirRodChargeDown(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_AIR_CHARGE_DOWN;
  Zero_AirChargeRod(z, MOTION(CM060_ZERO_ROD_CHARGE_DOWN_AIR, 0));
  ZERO_B4(z)->recoilJumpDx = VELOCITY(z)->x;
  if (ZERO_B4(z)->recoilJumpState != RECOIL_JUMP_NONE) {
    z->mode[1] = ZERO_AIR;
    z->mode[2] = AIR_JUMP;
    z->mode[3] = ROD_JUMP;
    ZERO_B4(z)->attackState8[1] = ROD_RECOIL_JUMP;
    ZERO_B4(z)->attackState8[2] = 0;
  }
}

// 0x0802FDC8
// リコイルジャンプで跳び上がっている間, 地上から跳んだか空中から跳んだかでモーションを保ち, 下に向かい始めたら攻撃を終える
static void Zero_AirRecoilJump(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    if (ZERO_B4(z)->prevMotion == MOTION(CM057_ZERO_ROD_CHARGE_DOWN, 0)) {
      GotoSpriteAnimation(z, MOTION(CM057_ZERO_ROD_CHARGE_DOWN, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
      ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_FROM_GROUND;
    } else {
      GotoSpriteAnimation(z, MOTION(CM060_ZERO_ROD_CHARGE_DOWN_AIR, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
      ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_FROM_AIR;
    }
    ZERO_B4(z)->attackState8[2]++;
  }

  if (ZERO_B4(z)->recoilJumpState == RECOIL_JUMP_FROM_GROUND) {
    ZERO_B4(z)->rodID = ROD_ID_RECOIL_JUMP;
    Zero_KeepMotion(z, MOTION(CM057_ZERO_ROD_CHARGE_DOWN, 1));
  } else {
    ZERO_B4(z)->rodID = ROD_ID_AIR_RECOIL_JUMP;
    Zero_KeepMotion(z, MOTION(CM060_ZERO_ROD_CHARGE_DOWN_AIR, 1));
  }

  if (VELOCITY(z)->y >= 0) {
    GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

static void Zero_AirHandleShieldInput(Player*);
static void Zero_AirShield1(Player*);
static void Zero_AirShield2(Player*);
static void Zero_AirShieldThrow(Player*);
static void Zero_AirShieldSweep(Player*);
static void Zero_AirOrbitShield(Player*);

// 空中でシールドを構えている間はダッシュできない, シールドをどちらの枠にも入れていなければやめる
static void Zero_AirOnShield(Player* z) {
  static const PlayerFunc sShieldRoutines[] = {
      [SHIELD_INPUT] = Zero_AirHandleShieldInput,
      [SHIELD_GUARD] = Zero_AirShield1,
      [SHIELD_UNGUARD] = Zero_AirShield2,
      [SHIELD_THROW] = Zero_AirShieldThrow,
      [SHIELD_SWEEP] = Zero_AirShieldSweep,
      [SHIELD_ORBIT] = Zero_AirOrbitShield,
  };
  if ((ZERO_B4(z)->status.weapons[0] != WEAPON_SHIELD) && (ZERO_B4(z)->status.weapons[1] != WEAPON_SHIELD)) {
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    return;
  }

  ZERO_B4(z)->cannotDash = TRUE;
  (sShieldRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 空中でシールドの入力を見て, チャージやコマンドと EX スキルでシールドの使い方を決める
// 0x0802FF1C
static void Zero_AirHandleShieldInput(Player* z) {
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
      Zero_AirOrbitShield(z);
    } else if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SWEEP)) >> EXSKILL_ID_SWEEP) {
      ZERO_B4(z)->attackState8[1] = SHIELD_SWEEP;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_AirShieldSweep(z);
    } else {
      ZERO_B4(z)->attackState8[1] = SHIELD_THROW;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_AirShieldThrow(z);
    }
  } else if (Zero_IsAttackOK(z, NULL) == ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_GUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_AirShield1(z);
  } else {
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 0x0803007C
// 空中でシールドを構える, 構えている間にほかの武器で攻撃したらそちらへ, ボタンを離したら構えを解く
static void Zero_AirShield1(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_AIR;

  m = MOTION_VALUE(z);
  if (m != MOTION(CM043_ZERO_SHIELD_AIR, 0)) {
    SetSpriteAnimation(z, MOTION(CM043_ZERO_SHIELD_AIR, 0));
  }

  if (ZERO_B4(z)->attackState8[2] == 0) {
    CreateWeaponShieldGuard(z, SHIELD_GUARD_AIR);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    const u8 ok = Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon);
    if (ok == ATTACK_INPUT_PRESSED) {
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
      ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
      Zero_AirAttack(z);
    } else if (ok != ATTACK_INPUT_SHIELD_HOLD) {
      ZERO_B4(z)->attackState8[1] = SHIELD_UNGUARD;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_AirShield2(z);
    }
  }
}

// 0x08030104
// 構えを解くモーション, その間も次の攻撃を受け付け, 終わったら上昇中か落下中の空中のモーションに戻る
static void Zero_AirShield2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM043_ZERO_SHIELD_AIR, 2));
    ZERO_B4(z)->attackState8[2]++;
  }

  ZERO_B4(z)->cannotShield = TRUE;
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_AirAttack(z);
  } else if (IsSpriteAnimEnd(z)) {
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 0x080301A0
// 空中でチャージしたシールドを投げる
static void Zero_AirShieldThrow(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_AIR;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_NORMAL);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 0));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM044_ZERO_SHIELD_THROW_AIR, 0)) {
    GotoSpriteAnimation(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 空中で EX スキルのクロールシールドを投げる
static void Zero_AirShieldSweep(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_AIR;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1));
    CreateWeaponShieldFly(z, SHIELD_FLY_SWEEP);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1)) {
    GotoSpriteAnimation(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}

// 空中で EX スキルのサーキュラシールドを投げる
static void Zero_AirOrbitShield(Player* z) {
  MotionID m;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_AIR;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1));
    CreateWeaponShieldFly(z, SHIELD_FLY_ORBIT);
    ZERO_B4(z)->attackState8[2]++;
  }
  Zero_KeepMotion(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1)) {
    GotoSpriteAnimation(z, MOTION(CM044_ZERO_SHIELD_THROW_AIR, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
}
