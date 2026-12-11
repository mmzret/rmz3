#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

static void Zero_StartIdleAttack(Player*);
static void Zero_TryIdleAttack(Player*);
static void Zero_IdleAttackNop(Player*);

static void Zero_IdleOnBuster(Player*);

void Zero_UpdateIdleAttack(Player* z) {
  static const PlayerFunc sAttackRoutines[] = {
      [ATTACK_STATE_INIT] = Zero_StartIdleAttack,
      [ATTACK_STATE_READY] = Zero_TryIdleAttack,
      [ATTACK_STATE_NOP] = Zero_IdleAttackNop,
      [ATTACK_STATE_ATTACKING] = Zero_IdleAttack,
  };
  (sAttackRoutines[ZERO_B4(z)->attackState8[0]])(z);
}

static void Zero_StartIdleAttack(Player* z) {
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_READY;
  Zero_TryIdleAttack(z);
}

// 攻撃できれば攻撃を始める, できなくても強制する武器 (forceWeapon) があればその武器で始める
static void Zero_TryIdleAttack(Player* z) {
  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->forceWeapon = 0xFF;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_IdleAttack(z);
  } else if (ZERO_B4(z)->forceWeapon != 0xFF) {
    ZERO_B4(z)->usingWeapon = ZERO_B4(z)->forceWeapon;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_IdleAttack(z);
  } else {
    ZERO_B4(z)->forceWeapon |= 0xFF;
  }
}

static void Zero_IdleAttackNop(Player* z) {}

void Zero_IdleAttack(Player* z) {
  static const PlayerFunc sWeaponRoutines[] = {
      [WEAPON_BUSTER] = Zero_IdleOnBuster,
      [WEAPON_SABER] = Zero_IdleOnSaber,
      [WEAPON_ROD] = Zero_IdleOnRod,
      [WEAPON_SHIELD] = Zero_IdleOnShield,
  };
  (sWeaponRoutines[ZERO_B4(z)->usingWeapon])(z);
}

static void Zero_IdleBuster0(Player*);
static void Zero_IdleBuster1(Player*);
static void Zero_IdleBuster2(Player*);
static void Zero_IdleBuster3(Player*);

// 0x0802D0B8
// バスターを撃つ段階 (attackState8[1]) ごとの処理を呼ぶ
static void Zero_IdleOnBuster(Player* z) {
  static const PlayerFunc sBusterSteps[] = {
      [BUSTER_SHOOT] = Zero_IdleBuster0,
      [BUSTER_MOTION_1] = Zero_IdleBuster1,
      [BUSTER_MOTION_2] = Zero_IdleBuster2,
      [BUSTER_COOLDOWN] = Zero_IdleBuster3,
  };
  (sBusterSteps[ZERO_B4(z)->attackState8[1]])(z);
}

// バスターを撃つ, 弾が出せなければやめる, 空中から着地したところなら空中で撃つモーションから始める
static void Zero_IdleBuster0(Player* z) {
  Weapon* w = Zero_CreateBuster(z, -PIXEL(30), -PIXEL(21), (z->flags & X_FLIP) != 0);
  if (w == NULL) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  } else {
    if (ZERO_B4(z)->prevMode == ZERO_AIR) {
      SetSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 3));
      ZERO_B4(z)->atkCooltime = 2;
    } else {
      SetSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1));
    }

    ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_1;
    Zero_IdleBuster1(z);
  }
}

// 撃つモーションの 1 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_IdleBuster1(Player* z) {
  MotionID m;

  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m == MOTION(CM011_ZERO_BUSTER_AIR, 3)) {
    ZERO_B4(z)->atkCooltime--;
    if (ZERO_B4(z)->atkCooltime == 0xFF) {
      ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
      ZERO_B4(z)->atkCooltime = 4;
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 1, 4);
    }
  } else {
    if (m != MOTION(CM008_ZERO_BUSTER, 1)) {
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 0, ZERO_B4(z)->atkCooltime);
    }
    ZERO_B4(z)->atkCooltime = z->motion.duration;
    if (z->motion.duration < 2) {
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 1, 4);
      ZERO_B4(z)->attackState8[1] = BUSTER_MOTION_2;
    }
  }
}

// 撃つモーションの 2 コマ目を出し切るのを待つ, 途中でモーションを変えられたら残りの時間から出し直す
static void Zero_IdleBuster2(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }

  m = MOTION_VALUE(z);
  if (m == MOTION(CM011_ZERO_BUSTER_AIR, 4)) {
    ZERO_B4(z)->atkCooltime--;
    if (ZERO_B4(z)->atkCooltime == 0xFF) {
      ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
      ZERO_B4(z)->atkCooltime = 16;
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 2, 16);
    }
  } else {
    if (m != MOTION(CM008_ZERO_BUSTER, 1)) {
      if (ZERO_B4(z)->prevMode == ZERO_AIR) {
        SetSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 4));
        return;
      }
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 1, ZERO_B4(z)->atkCooltime);
    }

    ZERO_B4(z)->atkCooltime = z->motion.duration;
    if (z->motion.duration < 2) {
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 2, 16);
      ZERO_B4(z)->atkCooltime = 16;
      ZERO_B4(z)->attackState8[1] = BUSTER_COOLDOWN;
    }
  }
}

// 撃った後の硬直, 終わったら攻撃をやめる, その間も次の攻撃を受け付ける
static void Zero_IdleBuster3(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m != MOTION(CM008_ZERO_BUSTER, 1)) {
    if (ZERO_B4(z)->prevMode == ZERO_AIR) {
      SetSpriteAnimation(z, MOTION(CM011_ZERO_BUSTER_AIR, 4));
    } else {
      GotoSpriteAnimation(z, MOTION(CM008_ZERO_BUSTER, 1), 2, ZERO_B4(z)->atkCooltime);
    }
  }

  ZERO_B4(z)->atkCooltime--;
  if (ZERO_B4(z)->atkCooltime == 0xFF) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_IdleAttack(z);
  }
}

static void Zero_IdleHandleSaberInput(Player*);
static void Zero_IdleTripleSlash1(Player*);
static void Zero_IdleTripleSlash2(Player*);
static void Zero_IdleTripleSlash3(Player*);
static void Zero_IdleSlashUp(Player*);
static void Zero_IdleThrowBlade(Player*);
static void Zero_IdleSplitHeavens(Player*);
static void Zero_IdleSaberSmash(Player*);

// 0x0802D374
// セイバーを振っている間は動けず, シールドも構えられない, 振る技の段階 (attackState8[1]) ごとの処理を呼ぶ
void Zero_IdleOnSaber(Player* z) {
  static const PlayerFunc sRoutines[] = {
      [IDLE_SABER_INPUT] = Zero_IdleHandleSaberInput,
      [IDLE_SABER_TRIPLE_1] = Zero_IdleTripleSlash1,
      [IDLE_SABER_TRIPLE_2] = Zero_IdleTripleSlash2,
      [IDLE_SABER_TRIPLE_3] = Zero_IdleTripleSlash3,
      [IDLE_SABER_CHARGE] = Zero_IdleChargeSaber,
      [IDLE_SABER_SLASH_UP] = Zero_IdleSlashUp,
      [IDLE_SABER_THROW_BLADE] = Zero_IdleThrowBlade,
      [IDLE_SABER_SPLIT_HEAVENS] = Zero_IdleSplitHeavens,
      [IDLE_SABER_SMASH] = Zero_IdleSaberSmash,
  };
  if (ZERO_B4(z)->chargeSaberCarryOver) {
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_CHARGE;
  }

  ZERO_B4(z)->cannotMove = TRUE;
  ZERO_B4(z)->cannotShield = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x0802D3D0
// 立ち止まってセイバーを振るとき, チャージとコマンドと EX スキルからチャージセイバー, テンレツジン, ザンエイダン, 三段斬りのどれを出すか決める
static void Zero_IdleHandleSaberInput(Player* z) {
  u8 charge;
  ZERO_B4(z)->tripleSlashCounter = 0;

  // セイバーを入れている枠のチャージを見る, 前と下のコマンドを入れ終えていればチャージしていなくてもチャージ斬りにする
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SABER) {
    charge = Zero_GetWeaponCharge(z, FALSE);
  } else {
    charge = Zero_GetWeaponCharge(z, TRUE);
  }
  if (ZERO_B4(z)->input.cmdForwardDown.step == COMMAND_STEP_DONE) {
    charge = FULL_CHARGE;
  }

  if (charge == FULL_CHARGE) {
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_CHARGE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleChargeSaber(z);
    return;
  }

  if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SPLIT)) && (ZERO_B4(z)->input.pad & PAD_UP)) {
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_SPLIT_HEAVENS;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleSplitHeavens(z);
    return;
  }

  if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_THROW)) && (ZERO_B4(z)->input.pad & PAD_DOWN)) {
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_THROW_BLADE;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleThrowBlade(z);
    return;
  }

  ZERO_B4(z)->attackState8[1] = IDLE_SABER_TRIPLE_1;
  ZERO_B4(z)->attackState8[2] = 0;
  Zero_IdleTripleSlash1(z);
}

// 0x0802D4A8
// 三段斬りの 1 段目, 振っている間にもう一度セイバーを押していたら 2 段目へつなぐ (ハードモードではつながらない)
static void Zero_IdleTripleSlash1(Player* z) {
  WeaponIDu8 w[4];

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM014_ZERO_SABER_TRIPLE1, 0));
    ZERO_B4(z)->tripleSlashCounter = 0;
    ZERO_B4(z)->attackState8[2]++;
  } else {
    if ((ZERO_B4(z)->attackState8[2] == 1) && (z->motion.duration < 2)) {
      CreateWeaponSaber(z, SABER_TRIPLE_1);
      ZERO_B4(z)->attackState8[2]++;
    }
    if (ZERO_B4(z)->attackState8[2] > 1) {
      ZERO_B4(z)->cannotMove = TRUE;
    }
    if (Zero_IsAttackOK(z, w) && (w[0] == WEAPON_SABER)) {
      ZERO_B4(z)->tripleSlashCounter++;
    }
    Zero_KeepMotion(z, MOTION(CM014_ZERO_SABER_TRIPLE1, 0));
  }

  if ((ZERO_B4(z)->status.playerGameMode != GAMEMODE_HARD) && (z->motion.cmdIdx >= 4) && (ZERO_B4(z)->tripleSlashCounter > 0)) {
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_TRIPLE_2;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleTripleSlash2(z);
    return;
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// 0x0802D59C
// 三段斬りの 2 段目, もう一度セイバーを押していたら 3 段目へつなぐ, そのとき上ならリゼタスで斬り上げ, 下ならコッタスで斬影弾に変わる
static void Zero_IdleTripleSlash2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM015_ZERO_SABER_TRIPLE2, 0));
    CreateWeaponSaber(z, SABER_TRIPLE_2);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    WeaponIDu8 w[4];
    if (Zero_IsAttackOK(z, w) && (w[0] == WEAPON_SABER)) ZERO_B4(z)->tripleSlashCounter++;
    Zero_KeepMotion(z, MOTION(CM015_ZERO_SABER_TRIPLE2, 0));
  }

  if ((z->motion.cmdIdx >= 4) && (ZERO_B4(z)->tripleSlashCounter > 1)) {
    if ((ZERO_B4(z)->input.pad & PAD_UP) && Zero_IsElfUsed(z, ELF_LIZETUS)) {
      ZERO_B4(z)->attackState8[1] = IDLE_SABER_SLASH_UP;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleSlashUp(z);
    } else if ((ZERO_B4(z)->input.pad & PAD_DOWN) && Zero_IsElfUsed(z, ELF_COTTUS)) {
      ZERO_B4(z)->attackState8[1] = IDLE_SABER_THROW_BLADE;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleThrowBlade(z);
    } else {
      ZERO_B4(z)->attackState8[1] = IDLE_SABER_TRIPLE_3;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleTripleSlash3(z);
    }
  }
  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// 0x0802D6B4
// 三段斬りの 3 段目
static void Zero_IdleTripleSlash3(Player* z) {
  WeaponIDu8 w[4];

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM016_ZERO_SABER_TRIPLE3, 0));
    CreateWeaponSaber(z, SABER_TRIPLE_3);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    if (Zero_IsAttackOK(z, w) && (w[0] == WEAPON_SABER)) {
      ZERO_B4(z)->tripleSlashCounter++;
    }
    Zero_KeepMotion(z, MOTION(CM016_ZERO_SABER_TRIPLE3, 0));
  }

  // 隠しアビリティ (ノーマルヘッド, ライト, クイック) なら, もう一度セイバーを押して上を入れると龍炎刃につなぐ
  if ((z->motion.cmdIdx >= 6) && (ZERO_B4(z)->tripleSlashCounter >= 2) && (ZERO_B4(z)->input.pad & PAD_UP) && (ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SPLIT)) && (ZERO_B4(z)->status.head == HEAD_CHIP_NONE) && (ZERO_B4(z)->status.body == BODY_CHIP_LIGHT) &&
      (ZERO_B4(z)->status.foot == FOOT_CHIP_QUICK)) {
    z->mode[1] = ZERO_AIR;
    z->mode[2] = AIR_JUMP;
    z->mode[3] = SPLIT_HEAVENS_JUMP;
    ZERO_B4(z)->attackState8[1] = AIR_SABER_SPLIT_HEAVENS;
    ZERO_B4(z)->attackState8[2] = 0;
    return;
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// 0x0802D798
// チャージ斬り, 振っている間はチャージセイバー中の印を立てる
void Zero_IdleChargeSaber(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM020_ZERO_SABER_CHARGE, 0));
    CreateWeaponSaber(z, SABER_CHARGE);
    ZERO_B4(z)->attackState8[2]++;
  } else if (ZERO_B4(z)->chargeSaberCarryOver) {
    GotoSpriteAnimation(z, MOTION(CM020_ZERO_SABER_CHARGE, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  } else {
    Zero_KeepMotion(z, MOTION(CM020_ZERO_SABER_CHARGE, 0));
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  } else {
    ZERO_B4(z)->chargeSaber = CHARGE_SABER_GROUND;
  }
}

// 0x0802D834
// 斬り上げ
static void Zero_IdleSlashUp(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM017_ZERO_SABER_SLASH_UP, 0));
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM017_ZERO_SABER_SLASH_UP, 0));
    if ((ZERO_B4(z)->attackState8[2] == 1) && (z->motion.duration < 2)) {
      CreateWeaponSaber(z, SABER_SLASH_UP);
      ZERO_B4(z)->attackState8[2]++;
    }
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// 0x0802D8A4
// 斬影弾
static void Zero_IdleThrowBlade(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM019_ZERO_SABER_ZANEIDAN, 0));
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM019_ZERO_SABER_ZANEIDAN, 0));
    if ((ZERO_B4(z)->attackState8[2] == 1) && (z->motion.duration < 2)) {
      CreateWeaponSaber(z, SABER_ZANEIDAN);
      ZERO_B4(z)->attackState8[2]++;
    }
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// 龍炎刃の構え, 振り終えたら跳び上がる
static void Zero_IdleSplitHeavens(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 0));
    ZERO_B4(z)->attackState8[2]++;
  } else {
    Zero_KeepMotion(z, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 0));
    if ((ZERO_B4(z)->attackState8[2] == 1) && (z->motion.duration < 2)) {
      if (ZERO_B4(z)->status.element == ELEMENT_FLAME) {
        CreateWeaponSaber(z, SABER_TENRETUJIN_FIRE);
      } else {
        CreateWeaponSaber(z, SABER_TENRETUJIN);
      }
      ZERO_B4(z)->attackState8[2]++;
    }
  }

  if (IsSpriteAnimEnd(z)) {
    z->mode[1] = ZERO_AIR;
    z->mode[2] = AIR_JUMP;
    z->mode[3] = SPLIT_HEAVENS_JUMP;
    ZERO_B4(z)->attackState8[1] = AIR_SABER_SPLIT_HEAVENS;
    ZERO_B4(z)->attackState8[2] = 0;
  }
}

// 落砕牙で着地した後の斬り
static void Zero_IdleSaberSmash(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM027_ZERO_SABER_SMASH, 1));
    ZERO_B4(z)->attackState8[2]++;
  }

  Zero_KeepMotion(z, MOTION(CM027_ZERO_SABER_SMASH, 1));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM027_ZERO_SABER_SMASH, 1)) {
    GotoSpriteAnimation(z, MOTION(CM027_ZERO_SABER_SMASH, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

static void Zero_IdleHandleRodInput(Player*);
static void Zero_IdleRodHorizontal0(Player*);
static void Zero_IdleRodHorizontal1(Player*);
static void Zero_IdleRodUp0(Player*);
static void Zero_IdleRodUp1(Player*);
static void Zero_IdleRodDown0(Player*);
static void Zero_IdleRodDown1(Player*);
static void Zero_IdleRodChargeHorizontal(Player*);
static void Zero_IdleRodChargeUp(Player*);
static void Zero_IdleRodChargeDown(Player*);
static void Zero_IdleRodNop(Player*);
static void Zero_IdleThousandSlash(Player*);

// 0x0802DA20
// ロッドを振っている間は動けない, 振り方の段階 (attackState8[1]) ごとの処理を呼ぶ
void Zero_IdleOnRod(Player* z) {
  static const PlayerFunc sRoutines[] = {
      [ROD_INPUT] = Zero_IdleHandleRodInput,
      [ROD_HORIZONTAL_0] = Zero_IdleRodHorizontal0,
      [ROD_HORIZONTAL_1] = Zero_IdleRodHorizontal1,
      [ROD_UP_0] = Zero_IdleRodUp0,
      [ROD_UP_1] = Zero_IdleRodUp1,
      [ROD_DOWN_0] = Zero_IdleRodDown0,
      [ROD_DOWN_1] = Zero_IdleRodDown1,
      [ROD_CHARGE_HORIZONTAL] = Zero_IdleRodChargeHorizontal,
      [ROD_CHARGE_UP] = Zero_IdleRodChargeUp,
      [ROD_CHARGE_DOWN] = Zero_IdleRodChargeDown,
      [ROD_RECOIL_JUMP] = Zero_IdleRodNop,
      [ROD_THOUSAND_SLASH] = Zero_IdleThousandSlash,
  };
  ZERO_B4(z)->cannotMove = TRUE;
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 0x0802DA64
// 地上のリコイルロッドの入力を見て, チャージの有無とコマンドや十字キーの向きで振り方を決める
static void Zero_IdleHandleRodInput(Player* z) {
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
    Zero_IdleRodChargeHorizontal(z);
    return;
  }
  if (ZERO_B4(z)->input.cmdForwardUp.step == COMMAND_STEP_DONE) {
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_UP;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleRodChargeUp(z);
    return;
  }
  if (ZERO_B4(z)->input.cmdForwardDown.step == COMMAND_STEP_DONE) {
    ZERO_B4(z)->recoilJumpDx = CalcDx(z);
    ZERO_B4(z)->attackState8[1] = ROD_CHARGE_DOWN;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleRodChargeDown(z);
    return;
  }

  if (charge == FULL_CHARGE) {
    // ↑ と ↓ で突く向きを変える, 下に突くとリコイルジャンプになるので跳ぶ速さを覚える
    ZERO_B4(z)->attackState8[2] = 0;
    if (ZERO_B4(z)->input.pad & PAD_UP) {
      ZERO_B4(z)->attackState8[1] = ROD_CHARGE_UP;
      Zero_IdleRodChargeUp(z);
    } else if (ZERO_B4(z)->input.pad & PAD_DOWN) {
      ZERO_B4(z)->recoilJumpDx = CalcDx(z);
      ZERO_B4(z)->attackState8[1] = ROD_CHARGE_DOWN;
      Zero_IdleRodChargeDown(z);
    } else {
      ZERO_B4(z)->attackState8[1] = ROD_CHARGE_HORIZONTAL;
      Zero_IdleRodChargeHorizontal(z);
    }
    return;
  }

  ZERO_B4(z)->attackState8[2] = 0;
  if (Zero_Is1000Slash(z)) {
    ZERO_B4(z)->attackState8[1] = ROD_THOUSAND_SLASH;
    Zero_IdleThousandSlash(z);
  } else if (ZERO_B4(z)->rodToggle) {
    // 続けて振るときは 2 振り目のモーション
    if (ZERO_B4(z)->input.pad & PAD_UP) {
      ZERO_B4(z)->attackState8[1] = ROD_UP_1;
      Zero_IdleRodUp1(z);
    } else if (ZERO_B4(z)->input.pad & PAD_DOWN) {
      ZERO_B4(z)->attackState8[1] = ROD_DOWN_1;
      Zero_IdleRodDown1(z);
    } else {
      ZERO_B4(z)->attackState8[1] = ROD_HORIZONTAL_1;
      Zero_IdleRodHorizontal1(z);
    }
  } else {
    if (ZERO_B4(z)->input.pad & PAD_UP) {
      ZERO_B4(z)->attackState8[1] = ROD_UP_0;
      Zero_IdleRodUp0(z);
    } else if (ZERO_B4(z)->input.pad & PAD_DOWN) {
      ZERO_B4(z)->attackState8[1] = ROD_DOWN_0;
      Zero_IdleRodDown0(z);
    } else {
      ZERO_B4(z)->attackState8[1] = ROD_HORIZONTAL_0;
      Zero_IdleRodHorizontal0(z);
    }
  }
}

// 前に突く, 続けて振るときは 2 振り目のモーションにする
static void Zero_IdleRodHorizontal0(Player* z) {
  if (ZERO_B4(z)->rodToggle != 0) {
    ZERO_B4(z)->attackState8[1] = ROD_HORIZONTAL_1;
    Zero_IdleRodHorizontal1(z);
    return;
  }
  ZERO_B4(z)->rodID = ROD_ID_IDLE_HORIZONTAL_0;
  Zero_IdleSwingRod(z, MOTION(CM030_ZERO_ROD, 0), 0);
}

static void Zero_IdleRodHorizontal1(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_HORIZONTAL_1;
  Zero_IdleSwingRod(z, MOTION(CM030_ZERO_ROD, 1), 1);
}

// 上に突く, 続けて振るときは 2 振り目のモーションにする
static void Zero_IdleRodUp0(Player* z) {
  if (ZERO_B4(z)->rodToggle != 0) {
    ZERO_B4(z)->attackState8[1] = ROD_UP_1;
    Zero_IdleRodUp1(z);
    return;
  }
  ZERO_B4(z)->rodID = ROD_ID_IDLE_UP_0;
  Zero_IdleSwingRod(z, MOTION(CM031_ZERO_ROD_UP, 0), 0);
}

static void Zero_IdleRodUp1(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_UP_1;
  Zero_IdleSwingRod(z, MOTION(CM031_ZERO_ROD_UP, 1), 1);
}

static void Zero_IdleRodDown0(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_DOWN_0;
  Zero_IdleSwingRod(z, MOTION(CM032_ZERO_ROD_DOWN, 0), 0);
}

static void Zero_IdleRodDown1(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_DOWN_1;
  Zero_IdleSwingRod(z, MOTION(CM032_ZERO_ROD_DOWN, 1), 1);
}

static void Zero_IdleRodChargeHorizontal(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_CHARGE_HORIZONTAL;
  Zero_IdleChargeRod(z, MOTION(CM055_ZERO_ROD_CHARGE, 0));
}

static void Zero_IdleRodChargeUp(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_CHARGE_UP;
  Zero_IdleChargeRod(z, MOTION(CM056_ZERO_ROD_CHARGE_UP, 0));
}

// チャージしたロッドを下に突く, 床を突いたらリコイルジャンプで跳び上がる
static void Zero_IdleRodChargeDown(Player* z) {
  ZERO_B4(z)->rodID = ROD_ID_IDLE_CHARGE_DOWN;
  Zero_IdleChargeRod(z, MOTION(CM057_ZERO_ROD_CHARGE_DOWN, 0));
  if (ZERO_B4(z)->recoilJumpState != RECOIL_JUMP_NONE) {
    z->mode[1] = ZERO_AIR;
    z->mode[2] = AIR_JUMP;
    z->mode[3] = ROD_JUMP;
    ZERO_B4(z)->attackState8[1] = ROD_RECOIL_JUMP;
    ZERO_B4(z)->attackState8[2] = 0;
  }
}

static void Zero_IdleRodNop(Player* z) {}

NON_MATCH static void Zero_IdleThousandSlash(Player* z) {
#ifdef NONMATCHING_C
  MotionID m;
  WeaponIDu8 w[4];

  ZERO_B4(z)->rodID = ROD_ID_THOUSAND_SLASH;
  ZERO_B4(z)->cannotShield = TRUE;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM030_ZERO_ROD, 2));
    ZERO_B4(z)->rodBufferedInputs = 0;
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, MOTION(CM030_ZERO_ROD, 2));
  m = MOTION_VALUE(z);
  if (m != MOTION(CM030_ZERO_ROD, 2)) {
    GotoSpriteAnimation(z, MOTION(CM030_ZERO_ROD, 2), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    if ((ZERO_B4(z)->rodBufferedInputs != 0) && (ZERO_B4(z)->rodBufferedInputs > 2)) {
      ZERO_B4(z)->attackState8[2] = 0;
      return;
    }

    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
    ZERO_B4(z)->rodID = ROD_ID_NONE;
    return;
  }

  if (Zero_IsAttackOK(z, w) && w[0] == WEAPON_ROD) {
    ZERO_B4(z)->rodBufferedInputs++;
  }
#else
  INCFUNC("asm/func/Zero_IdleThousandSlash.inc");
#endif
}

static void Zero_IdleHandleShieldInput(Player*);
static void Zero_IdleShield1(Player*);
static void Zero_IdleShield2(Player*);

// シールドを構えている間はダッシュできない, シールドをどちらの枠にも入れていなければやめる
void Zero_IdleOnShield(Player* z) {
  static const PlayerFunc sShieldRoutines[] = {
      [SHIELD_INPUT] = Zero_IdleHandleShieldInput,
      [SHIELD_GUARD] = Zero_IdleShield1,
      [SHIELD_UNGUARD] = Zero_IdleShield2,
      [SHIELD_THROW] = Zero_IdleShieldThrow,
      [SHIELD_SWEEP] = Zero_IdleShieldSweep,
      [SHIELD_ORBIT] = Zero_IdleOrbitShield,
  };
  if ((ZERO_B4(z)->status.weapons[0] != WEAPON_SHIELD) && (ZERO_B4(z)->status.weapons[1] != WEAPON_SHIELD)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
    return;
  }

  ZERO_B4(z)->cannotDash = TRUE;
  (sShieldRoutines[ZERO_B4(z)->attackState8[1]])(z);
}

// 地上でシールドの入力を見て, チャージやコマンドと EX スキルでシールドの使い方を決める
static void Zero_IdleHandleShieldInput(Player* z) {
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
      Zero_IdleOrbitShield(z);
    } else if ((ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_SWEEP)) >> EXSKILL_ID_SWEEP) {
      ZERO_B4(z)->attackState8[1] = SHIELD_SWEEP;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleShieldSweep(z);
    } else {
      ZERO_B4(z)->attackState8[1] = SHIELD_THROW;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleShieldThrow(z);
    }
  } else if (Zero_IsAttackOK(z, NULL) == ATTACK_INPUT_SHIELD_HOLD) {
    ZERO_B4(z)->attackState8[1] = SHIELD_GUARD;
    ZERO_B4(z)->attackState8[2] = 0;
    Zero_IdleShield1(z);
  } else {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// シールドを構える, 構えている間にほかの武器で攻撃したらそちらへ, ボタンを離したら構えを解く
static void Zero_IdleShield1(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m != MOTION(CM040_ZERO_SHIELD_GUARD, 0)) {
    SetSpriteAnimation(z, MOTION(CM040_ZERO_SHIELD_GUARD, 0));
  }

  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_IDLE;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    CreateWeaponShieldGuard(z, SHIELD_GUARD_IDLE);
    ZERO_B4(z)->attackState8[2]++;
  } else {
    u8 ok = Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon);
    if (ok == ATTACK_INPUT_PRESSED) {
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
      ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
      Zero_IdleAttack(z);
    } else if (ok != ATTACK_INPUT_SHIELD_HOLD) {
      ZERO_B4(z)->attackState8[1] = SHIELD_UNGUARD;
      ZERO_B4(z)->attackState8[2] = 0;
      Zero_IdleShield2(z);
    }
  }
}

// 構えを解くモーション, その間も次の攻撃を受け付ける
static void Zero_IdleShield2(Player* z) {
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM040_ZERO_SHIELD_GUARD, 2));
    ZERO_B4(z)->attackState8[2]++;
  }

  ZERO_B4(z)->cannotShield = TRUE;

  if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_IdleAttack(z);
    return;
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// チャージしたシールドを投げる
void Zero_IdleShieldThrow(Player* z) {
  MotionID m;

  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_IDLE;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM041_ZERO_SHIELD_THROW, 0));
    CreateWeaponShieldFly(z, SHIELD_FLY_NORMAL);
    ZERO_B4(z)->attackState8[2]++;
  }

  ZERO_B4(z)->cannotMove = TRUE;

  Zero_KeepMotion(z, MOTION(CM041_ZERO_SHIELD_THROW, 0));

  m = MOTION_VALUE(z);
  if (m != MOTION(CM041_ZERO_SHIELD_THROW, 0)) {
    GotoSpriteAnimation(z, MOTION(CM041_ZERO_SHIELD_THROW, 0), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// EX スキルのクロールシールド, 地形に沿って転がるシールドを投げる
void Zero_IdleShieldSweep(Player* z) {
  MotionID m;

  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_IDLE;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM041_ZERO_SHIELD_THROW, 1));
    CreateWeaponShieldFly(z, SHIELD_FLY_SWEEP);
    ZERO_B4(z)->attackState8[2]++;
  }

  ZERO_B4(z)->cannotMove = TRUE;

  Zero_KeepMotion(z, MOTION(CM041_ZERO_SHIELD_THROW, 1));

  m = MOTION_VALUE(z);
  if (m != MOTION(CM041_ZERO_SHIELD_THROW, 1)) {
    GotoSpriteAnimation(z, MOTION(CM041_ZERO_SHIELD_THROW, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}

// EX スキルのサーキュラシールド, ゼロの周りを回るシールドを投げる
void Zero_IdleOrbitShield(Player* z) {
  MotionID m;

  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_IDLE;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, MOTION(CM041_ZERO_SHIELD_THROW, 1));
    CreateWeaponShieldFly(z, SHIELD_FLY_ORBIT);
    ZERO_B4(z)->attackState8[2]++;
  }

  ZERO_B4(z)->cannotMove = TRUE;

  Zero_KeepMotion(z, MOTION(CM041_ZERO_SHIELD_THROW, 1));

  m = MOTION_VALUE(z);
  if (m != MOTION(CM041_ZERO_SHIELD_THROW, 1)) {
    GotoSpriteAnimation(z, MOTION(CM041_ZERO_SHIELD_THROW, 1), ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }
}
