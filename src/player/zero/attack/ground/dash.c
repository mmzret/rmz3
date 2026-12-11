#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

static void Zero_StartDashAttack(Player*);
static void Zero_TryDashAttack(Player*);
static void Zero_DashAttackNop(Player*);
void Zero_DashAttack(Player* z);

void Zero_UpdateDashAttack(Player* z) {
  static const PlayerFunc sAttackRoutines[] = {
      [ATTACK_STATE_INIT] = Zero_StartDashAttack,
      [ATTACK_STATE_READY] = Zero_TryDashAttack,
      [ATTACK_STATE_NOP] = Zero_DashAttackNop,
      [ATTACK_STATE_ATTACKING] = Zero_DashAttack,
  };
  (sAttackRoutines[ZERO_B4(z)->attackState8[0]])(z);
}

static void Zero_StartDashAttack(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_READY;
  Zero_TryDashAttack(z);
}

// 0x0802EBBC
// 攻撃できれば攻撃を始める, できなくても強制する武器 (forceWeapon) があればその武器で始める
static void Zero_TryDashAttack(Player* z) {
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->forceWeapon = 0xFF;
    // シャドウダッシュ中に攻撃したら無敵を解いて色を戻す
    if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && ((ZERO_B4(z)->status.foot == FOOT_CHIP_SHADOW) || (ZERO_B4(z)->status.foot == FOOT_CHIP_ULTIMA))) {
      Player_LoadZeroPalette((Entity*)z, GetZeroColor(z));
      ZERO_B4(z)->bodyShape = BODY_SHAPE_DASH;
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_DashAttack(z);
  } else if (ZERO_B4(z)->forceWeapon != 0xFF) {
    ZERO_B4(z)->usingWeapon = ZERO_B4(z)->forceWeapon;
    // シャドウダッシュ中に攻撃したら無敵を解いて色を戻す
    if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && ((ZERO_B4(z)->status.foot == FOOT_CHIP_SHADOW) || (ZERO_B4(z)->status.foot == FOOT_CHIP_ULTIMA))) {
      Player_LoadZeroPalette((Entity*)z, GetZeroColor(z));
      ZERO_B4(z)->bodyShape = BODY_SHAPE_DASH;
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_DashAttack(z);
  } else {
    ZERO_B4(z)->forceWeapon |= 0xFF;
  }
}

static void Zero_DashAttackNop(Player* z) {}

static void Zero_DashOnBuster(Player*);
static void Zero_DashOnSaber(Player*);
static void Zero_DashOnRod(Player*);
static void Zero_DashOnShield(Player*);

void Zero_DashAttack(Player* z) {
  static const PlayerFunc sWeaponRoutines[] = {
      [WEAPON_BUSTER] = Zero_DashOnBuster,
      [WEAPON_SABER] = Zero_DashOnSaber,
      [WEAPON_ROD] = Zero_DashOnRod,
      [WEAPON_SHIELD] = Zero_DashOnShield,
  };
  (sWeaponRoutines[ZERO_B4(z)->usingWeapon])(z);
}

static void Zero_DashBuster0(Player*);
static void Zero_DashBuster1(Player*);
static void Zero_DashBuster2(Player*);
static void Zero_DashBuster3(Player*);

// ダッシュしながらバスターを撃つ段階 (attackState8[1]) ごとの処理を呼ぶ
static void Zero_DashOnBuster(Player* z) {
  static const PlayerFunc sBusterSteps[] = {
      [BUSTER_SHOOT] = Zero_DashBuster0,
      [BUSTER_MOTION_1] = Zero_DashBuster1,
      [BUSTER_MOTION_2] = Zero_DashBuster2,
      [BUSTER_COOLDOWN] = Zero_DashBuster3,
  };
  (sBusterSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// ダッシュしながらバスターを撃つ, 弾が出せなければやめる
static void Zero_DashBuster0(Player* z) {
  Weapon* w = Zero_CreateBuster(z, -PIXEL(36), -PIXEL(16), (z->flags & X_FLIP) != 0);
  if (w == NULL) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  } else {
    SetSpriteAnimation(z, MOTION(CM010_ZERO_BUSTER_DASH, 1));
    ZERO_B4(z)->atkCooltime = 2;
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_1;
    Zero_DashBuster1(z);
  }
}

// 撃つモーションの 1 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_DashBuster1(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM010_ZERO_BUSTER_DASH, 1)) {
    GotoSpriteAnimation(z, MOTION(CM010_ZERO_BUSTER_DASH, 1), 0, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM010_ZERO_BUSTER_DASH, 1), 1, 4);
    ZERO_B4(z)->atkCooltime = 4;
    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
  }
}

// 撃つモーションの 2 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_DashBuster2(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m != MOTION(CM010_ZERO_BUSTER_DASH, 1)) {
    GotoSpriteAnimation(z, MOTION(CM010_ZERO_BUSTER_DASH, 1), 1, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime = z->motion.duration;
  if (z->motion.duration < 2) {
    GotoSpriteAnimation(z, MOTION(CM010_ZERO_BUSTER_DASH, 1), 2, 16);
    ZERO_B4(z)->atkCooltime = 16;
    ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
  }
}

// 撃った後の硬直, 終わったらダッシュのモーションに戻る, その間も次の攻撃を受け付ける
static void Zero_DashBuster3(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m != MOTION(CM010_ZERO_BUSTER_DASH, 1)) {
    GotoSpriteAnimation(z, MOTION(CM010_ZERO_BUSTER_DASH, 1), 2, ZERO_B4(z)->atkCooltime);
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, MOTION(CM003_ZERO_DASH, 0));
  }

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    // シャドウダッシュ中に攻撃したら無敵を解いて色を戻す
    if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && ((ZERO_B4(z)->status.foot == FOOT_CHIP_SHADOW) || (ZERO_B4(z)->status.foot == FOOT_CHIP_ULTIMA))) {
      Player_LoadZeroPalette((Entity*)z, GetZeroColor(z));
      ZERO_B4(z)->bodyShape = BODY_SHAPE_DASH;
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_DashAttack(z);
  }
}

static void Zero_DashHandleSaberInput(Player*);
static void Zero_DashSaber(Player*);
static void Zero_DashGaleAttack(Player*);
static void Zero_DashRollingSaber(Player*);

// 0x0802EED0
// ダッシュしながらセイバーを振っている間は動けず, シールドも構えられない, 動けないときは立ち止まって振る
static void Zero_DashOnSaber(Player* z) {
  static const PlayerFunc sSaberRoutines[] = {
      [DASH_SABER_INPUT] = Zero_DashHandleSaberInput,
      [DASH_SABER_SLASH] = Zero_DashSaber,
      [DASH_SABER_GALE] = Zero_DashGaleAttack,
      [DASH_SABER_ROLLING] = Zero_DashRollingSaber,
  };
  if (ZERO_B4(z)->chargeSaberCarryOver) {
    z->mode[2] = GROUND_IDLE;
    Zero_IdleOnSaber(z);
    return;
  }

  ZERO_B4(z)->cannotMove = TRUE;
  ZERO_B4(z)->cannotShield = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sSaberRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x0802EF2C
// チャージしていれば立ち止まってチャージ斬り, 上下を押してマルサスを使っていれば回転斬り, 烈風撃を持っていれば烈風撃, それ以外はダッシュ斬り
static void Zero_DashHandleSaberInput(Player* z) {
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
  } else if ((ZERO_B4(z)->input.pad & (PAD_UP | PAD_DOWN)) && Zero_IsElfUsed(z, ELF_MALTHAS)) {
    ZERO_B4(z)->attackState8[1] = DASH_SABER_ROLLING;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_DashRollingSaber(z);
  } else if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_GALE)) >> EXSKILL_ID_GALE) {
    ZERO_B4(z)->attackState8[1] = DASH_SABER_GALE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_DashGaleAttack(z);
  } else {
    ZERO_B4(z)->attackState8[1] = DASH_SABER_SLASH;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_DashSaber(z);
  }
}

// 0x0802F008
// ダッシュ斬り, 斬りながらダッシュの速さから歩きの速さへ 16 フレームかけて落とす
static void Zero_DashSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM023_ZERO_SABER_DASH, 0));
    ZERO_B4(z)->atkCooltime = 16;
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM023_ZERO_SABER_DASH, 0));
    if (ZERO_B4(z)->attackState8[2] == 1) {
      if (z->motion.duration < 2) {
        CreateWeaponSaber(z, SABER_DASH);
        ZERO_B4(z)->attackState8[2]++;
      }
    } else if (IsSpriteAnimEnd(z)) {
      ZERO_B4(z)->cannotMove = FALSE;
      z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    }
  }

  if (ZERO_B4(z)->atkCooltime != 0) {
    ZERO_B4(z)->atkCooltime--;
    if (z->flags & X_FLIP) {
      VELOCITY(z)->x = CalcDx(z) + ((GetDashSpeed(z) - CalcDx(z)) * ZERO_B4(z)->atkCooltime) / 16;
    } else {
      VELOCITY(z)->x = -CalcDx(z) - ((GetDashSpeed(z) - CalcDx(z)) * ZERO_B4(z)->atkCooltime) / 16;
    }
  }
}

// 0x0802F134
// ダッシュ中の烈風撃, 攻撃しながらダッシュの速さから歩きの速さへ 24 フレームかけて落とす
static void Zero_DashGaleAttack(Player* z) {
  switch (ZERO_B4(z)->attackState8[2]) {
    case 0: {
      SetSpriteAnimation(z, MOTION(CM024_ZERO_GALE, 0));
      ZERO_B4(z)->atkCooltime = 24;
      ZERO_B4(z)->attackState8[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Zero_KeepMotion(z, MOTION(CM024_ZERO_GALE, 0));
      if (z->motion.duration < 2) {
        CreateWeaponSaber(z, SABER_REPUGEKI);
        ZERO_B4(z)->attackState8[2]++;
      }
      break;
    }
    case 2: {
      Zero_KeepMotion(z, MOTION(CM024_ZERO_GALE, 0));
      if (ZERO_B4(z)->atkCooltime < 9) {
        SetSpriteAnimation(z, MOTION(CM024_ZERO_GALE, 1));
        ZERO_B4(z)->attackState8[2]++;
      }
      break;
    }
    case 3: {
      if (IsSpriteAnimEnd(z)) {
        ZERO_B4(z)->cannotMove = FALSE;
        z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
        ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
      }
      break;
    }
  }
  if (ZERO_B4(z)->atkCooltime > 0) {
    ZERO_B4(z)->atkCooltime--;
    if (z->flags & X_FLIP) {
      VELOCITY(z)->x = CalcDx(z) + ((GetDashSpeed(z) - CalcDx(z)) * ZERO_B4(z)->atkCooltime) / 24;
    } else {
      VELOCITY(z)->x = -CalcDx(z) - ((GetDashSpeed(z) - CalcDx(z)) * ZERO_B4(z)->atkCooltime) / 24;
    }
  }
}

// ダッシュの勢いで回転斬りを続け, 1 周ごとに攻撃が押されていてマルサスを使っていればもう 1 周, そうでなければダッシュ斬りに移る
static void Zero_DashRollingSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM026_ZERO_SABER_AIR_ROLLING, 1));
    ZERO_B4(z)->tripleSlashCounter = 0;
    CreateWeaponSaber(z, SABER_DASH_ROLLING);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    WeaponIDu8 w[4];
    if (Zero_IsAttackOK(z, w) && (w[0] == WEAPON_SABER)) ZERO_B4(z)->tripleSlashCounter++;
    Zero_KeepMotion(z, MOTION(CM026_ZERO_SABER_AIR_ROLLING, 1));
    if (z->motion.state == ANIM_NEXT_GOTO) {
      if ((ZERO_B4(z)->tripleSlashCounter != 0) && Zero_IsElfUsed(z, ELF_MALTHAS)) {
        ZERO_B4(z)->tripleSlashCounter = 0;
      } else {
        ZERO_B4(z)->attackState8[1] = DASH_SABER_SLASH;
        ZERO_B4(z)->attackState8[2] = 0;
      }
    }
  }
  VELOCITY(z)->x = (z->flags & X_FLIP) ? GetDashSpeed(z) : -GetDashSpeed(z);
}

// ロッドは立ち止まって振る, 下に突いたときはダッシュの速さでリコイルジャンプする
static void Zero_DashOnRod(Player* z) {
  z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  Zero_IdleOnRod(z);
  ZERO_B4(z)->recoilJumpDx = GetDashSpeed(z);
}

// シールドは立ち止まって使う
static void Zero_DashOnShield(Player* z) {
  z->mode[1] = ZERO_GROUND;
  z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  Zero_IdleOnShield(z);
}
