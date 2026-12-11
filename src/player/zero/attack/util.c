#include "cyberelf_collection.h"
#include "global.h"
#include "mod.h"
#include "player.h"
#include "player/zero.h"
#include "weapon.h"

typedef bool8 (*WeaponOKFunc)(Player*);

static bool8 Zero_IsBusterOK(Player*);
static bool8 Zero_IsSaberOK(Player*);
static bool8 Zero_IsRodOK(Player*);
static bool8 Zero_IsShieldOK(Player*);

static const WeaponOKFunc sWeaponOKTable[4] = {
    [WEAPON_BUSTER] = Zero_IsBusterOK,  // 出ている弾が上限 (3 発, シュタスなら 4 発) に届いていないか
    [WEAPON_SABER] = Zero_IsSaberOK,    // 常にOK
    [WEAPON_ROD] = Zero_IsRodOK,        // 常にOK
    [WEAPON_SHIELD] = Zero_IsShieldOK,  // シールドを入れている枠がまだ攻撃中でないか
};

// 攻撃中の状態 (使っている武器, 動きの制限, 連射数など) を戻す
void Zero_ResetAttackState(Player* z) {
  ZERO_B4(z)->usingWeapon = WEAPON_BUSTER;
  ZERO_B4(z)->cannotMove = FALSE;
  ZERO_B4(z)->cannotDash = FALSE;
  ZERO_B4(z)->cannotShield = FALSE;
  ZERO_B4(z)->restrictB3 = FALSE;
  ZERO_B4(z)->forceWeapon = 0xFF;
  ZERO_B4(z)->bulletCount = 0;
  ZERO_B4(z)->rodHitBurstSerial = 0;
  ZERO_B4(z)->saberSmashElecCount = 0;
  ZERO_B4(z)->rodToggle = 0;
}

// 武器のボタンの入力と武器の状態から攻撃を出せるかを判定し (ZeroAttackInput), 出す武器を *w に入れる
u8 Zero_IsAttackOK(Player* z, WeaponIDu8* w) {
  u8 result = ATTACK_INPUT_NONE;
  WeaponIDu8 prev = WEAPON_BUSTER;
  if (w != NULL) {
    prev = w[0];
  }

  // メインの枠, シールドは押した瞬間か, チャージ中に押し続けているときを覚えておき, 使えるかは最後に確かめる
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SHIELD) {
    if (ZERO_B4(z)->input.pad & PAD_MAIN_NEW) {
      if (w != NULL) w[0] = ZERO_B4(z)->status.weapons[0];
      result = ATTACK_INPUT_PRESSED;
    } else if ((ZERO_B4(z)->input.pad & PAD_MAIN) && ZERO_B4(z)->status.charge[0]) {
      if (w != NULL) w[0] = ZERO_B4(z)->status.weapons[0];
      result = ATTACK_INPUT_SHIELD_HOLD;
    }
  } else if (ZERO_B4(z)->input.pad & PAD_MAIN_NEW) {
    if (w != NULL) w[0] = ZERO_B4(z)->status.weapons[0];
    if (sWeaponOKTable[ZERO_B4(z)->status.weapons[0]](z)) return ATTACK_INPUT_PRESSED;
  }

  // サブの枠, メインと同じ武器なら見ない, シールドは押した瞬間に使えなくても押し続けの判定に進む
  if (ZERO_B4(z)->status.weapons[0] != ZERO_B4(z)->status.weapons[1]) {
    if (ZERO_B4(z)->status.weapons[1] == WEAPON_SHIELD) {
      if (ZERO_B4(z)->input.pad & PAD_SUB_NEW) {
        if (w != NULL) w[0] = ZERO_B4(z)->status.weapons[1];
        if (sWeaponOKTable[ZERO_B4(z)->status.weapons[1]](z)) return ATTACK_INPUT_PRESSED;
      }
      if ((ZERO_B4(z)->input.pad & PAD_SUB) && ZERO_B4(z)->status.charge[1]) {
        if (w != NULL) w[0] = ZERO_B4(z)->status.weapons[1];
        if (sWeaponOKTable[ZERO_B4(z)->status.weapons[1]](z)) return ATTACK_INPUT_SHIELD_HOLD;
      }
    } else if (ZERO_B4(z)->input.pad & PAD_SUB_NEW) {
      if (w != NULL) w[0] = ZERO_B4(z)->status.weapons[1];
      if (sWeaponOKTable[ZERO_B4(z)->status.weapons[1]](z)) return ATTACK_INPUT_PRESSED;
    }
  }

  // メインのシールドは最後に使えるか確かめる
  if (result != ATTACK_INPUT_NONE) {
    if (w != NULL) {
      if (sWeaponOKTable[w[0]](z)) return result;
      result = ATTACK_INPUT_NONE;
    }
  }

  // 攻撃しないなら w を元に戻す
  if ((result == ATTACK_INPUT_NONE) && (w != NULL)) {
    w[0] = prev;
  }
  return result;
}

// 画面に出せる弾はふつう 3 発まで, シュタスを使っていれば 4 発まで
static bool8 Zero_IsBusterOK(Player* z) {
  if (Zero_IsElfUsed(z, ELF_SHUTHAS)) {
    if (ZERO_B4(z)->bulletCount >= 4) return FALSE;
  } else if (ZERO_B4(z)->bulletCount >= 3) {
    return FALSE;
  }
  return TRUE;
}

static bool8 Zero_IsSaberOK(Player* z) { return TRUE; }
static bool8 Zero_IsRodOK(Player* z) { return TRUE; }

// シールドを入れている枠の武器がもう攻撃中なら出せない, イベント中も出せない
static bool8 Zero_IsShieldOK(Player* z) {
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SHIELD) {
    if (ZERO_B4(z)->mainAttacking) return FALSE;
  } else if (ZERO_B4(z)->subAttacking) {
    return FALSE;
  }

  if (ZERO_B4(z)->input.raw & KEY_EVENT) return FALSE;
  return TRUE;
}

// 0x0803413C
// バスターの弾を撃つ, チャージの段階とアルティメットモードのコマンド, 属性と EX スキルで弾の種類を決める
// 残差は 199/202 命令 (塊 8), 原典は属性で弾を選ぶ前に c.x = isDirRight ? -x : x と c.y を入れ, isDirRight を << 24 した形で調べてその形のまま持ち, CreateWeaponBuster に渡すときに lsrs で戻す (isDirRight が 0..255 に収まっていると分かっていない扱い)
// Tier A は試済 (c.x の置き場所と書き方 4 通り, isDirRight をローカルに受ける, if/else), 未: isDirRight が 0..255 と分からなくなる書き方
NON_MATCH Weapon* Zero_CreateBuster(Player* z, s32 x, s32 y, bool8 isDirRight) {
#ifdef NONMATCHING_C
  u8 kind;
  Coords32 c;
  Weapon* w;

  // バスターを入れている枠のチャージの段階がそのまま弾の種類になる
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_BUSTER) {
    kind = Zero_GetWeaponCharge(z, FALSE);
  } else {
    kind = Zero_GetWeaponCharge(z, TRUE);
  }

  // アルティメットモードのコマンドならチャージしていなくてもチャージショットを撃つ, はしごではコマンドの向きを向いて撃つ
  if ((kind != BUSTER_FULL_CHARGE) && ((&ZERO_B4(z)->input)->cmdDownForward.step == COMMAND_STEP_DONE)) {
    if (z->mode[1] == ZERO_LADDER) {
      SET_FACING_2(z, (&ZERO_B4(z)->input)->cmdDownForward.isDirRight);
      isDirRight = (&ZERO_B4(z)->input)->cmdDownForward.isDirRight;
    }
    kind = BUSTER_SEMI_CHARGE;
    (&ZERO_B4(z)->input)->cmdDownForward.step = COMMAND_STEP_FIRST;
  }
  if ((&ZERO_B4(z)->input)->cmdDownForward2.step == DOWN_FORWARD2_STEP_DONE) {
    if (z->mode[1] == ZERO_LADDER) {
      SET_FACING_2(z, (&ZERO_B4(z)->input)->cmdDownForward2.isDirRight);
      isDirRight = (&ZERO_B4(z)->input)->cmdDownForward2.isDirRight;
    }
    kind = BUSTER_FULL_CHARGE;
    (&ZERO_B4(z)->input)->cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;
  }

  // フルチャージなら属性と EX スキルで弾が変わる
  if (kind == BUSTER_FULL_CHARGE) {
    switch (ZERO_B4(z)->status.element) {
      case ELEMENT_NONE: {
        if (ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_LASER)) kind = BUSTER_REFLECT_LASER;
        break;
      }
      case ELEMENT_THUNDER: {
        break;
      }
      case ELEMENT_FLAME: {
        if (ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_BURST)) kind = BUSTER_BURST_SHOT;
        break;
      }
      case ELEMENT_ICE: {
        if (ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_BLIZZ)) kind = BUSTER_BLIZZARD_ARROW;
        break;
      }
    }
  }

  if (isDirRight) x = -x;
  c.x = x, c.y = y;

  // 雷属性で V ショットを持っていれば, 上下を返した弾をもう 1 発撃つ
  w = CreateWeaponBuster(z, &c, kind, isDirRight, FALSE);
  if ((ZERO_B4(z)->status.element == ELEMENT_THUNDER) && (ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_VSHOT))) {
    CreateWeaponBuster(z, &c, kind, isDirRight, TRUE);
  }
  return w;
#else
  INCFUNC("asm/func/Zero_CreateBuster.inc");
#endif
}

// 攻撃のモーション m を保つ, ほかの処理にモーションを変えられても, 前のフレームまで m だったなら m の続きに戻す
void Zero_KeepMotion(Player* z, MotionID m) {
  MotionID cur = MOTION_VALUE(z);
  if ((cur != m) && (ZERO_B4(z)->prevMotion == m)) {
    GotoSpriteAnimation(z, m, ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }
}

static const u8 sFullChargeBorder[3] = {SECOND(2), SECOND(1.5), SECOND(1)};  // idx is ChargeSpeed
static const u8 sSemiChargeBorder[3] = {40, 30, 20};                         // idx is ChargeSpeed

/**
 * @brief メインかサブの武器のチャージの段階 (NO_CHARGE, SEMI_CHARGE, FULL_CHARGE) を返す
 * @return enum WeaponCharge
 */
u8 Zero_GetWeaponCharge(Player* p, bool8 isSubWeapon) {
  u8 frame, speed;
  bool32 isNotShield;

  if (!isSubWeapon) {
    frame = ZERO_B4(p)->mainChargeFrame;
    isNotShield = ZERO_B4(p)->status.weapons[0] != WEAPON_SHIELD;
  } else {
    frame = ZERO_B4(p)->subChargeFrame;
    isNotShield = ZERO_B4(p)->status.weapons[1] != WEAPON_SHIELD;
  }

  // シールドブーメラン以外はクイックチャージやクロックルでチャージが早くなる, 両方そろえて最速になるのはノーマルボディのときだけ (隠しアビリティのチャージ時間超短縮)
  speed = 0;
  if (isNotShield) {
    if (ZERO_B4(p)->status.head == HEAD_CHIP_QKCHARGE) speed = 1;
    if (Zero_IsElfUsed(p, ELF_CLOKKLE)) speed++;
    if ((ZERO_B4(p)->status.body != BODY_CHIP_NONE) && (speed == 2)) speed = 1;
  }

  if (frame >= sFullChargeBorder[speed]) return FULL_CHARGE;
  if (frame >= sSemiChargeBorder[speed]) return SEMI_CHARGE;
  return NO_CHARGE;
}

// 千裂斬を出すか, 千裂斬の EX スキルを持っていて, ロッドのボタンを 3 回以上連打していれば出す
bool8 Zero_Is1000Slash(Player* z) {
  u8 count;
  if (!(ZERO_B4(z)->status.exSkill & (1 << EXSKILL_ID_THOUSAND))) {
    return FALSE;
  }
  if (ZERO_B4(z)->status.weapons[0] == WEAPON_ROD) {
    count = Zero_CountRodButton(z, FALSE);
  } else {
    count = Zero_CountRodButton(z, TRUE);
  }
  if (count < 3) {
    return FALSE;
  }
  return TRUE;
}

// エルフや改造カードでバスターの攻撃力がどれだけ上がっているかを求める
u8 Zero_CalcBusterBonus(Player* z) {
  u8 bonus = Zero_IsElfUsed(z, ELF_BUSRAS) != 0;
  if (FLAG(gSystemSaveData.flags, MOD_BUSTER_ATK3)) return bonus + 3;
  if (FLAG(gSystemSaveData.flags, MOD_BUSTER_ATK2)) return bonus + 2;
  if (FLAG(gSystemSaveData.flags, MOD_BUSTER_ATK1)) return bonus + 1;
  return bonus;
}

// エルフや改造カードでセイバーの攻撃力がどれだけ上がっているかを求める
u8 Zero_CalcSaberBonus(Player* z) {
  u8 bonus = Zero_IsElfUsed(z, ELF_SABRAS) != 0;
  if (FLAG(gSystemSaveData.flags, MOD_SABER_ATK3)) return bonus + 3;
  if (FLAG(gSystemSaveData.flags, MOD_SABER_ATK2)) return bonus + 2;
  if (FLAG(gSystemSaveData.flags, MOD_SABER_ATK1)) return bonus + 1;
  return bonus;
}

// エルフや改造カードなどでリコイルロッドの攻撃力がどれだけ上がっているかを求める
u8 Zero_CalcRodBonus(Player* z) {
  u8 bonus = Zero_IsElfUsed(z, ELF_RODERAS) != 0;
  if (FLAG(gSystemSaveData.flags, MOD_ROD_ATK3)) return bonus + 3;
  if (FLAG(gSystemSaveData.flags, MOD_ROD_ATK2)) return bonus + 2;
  if (FLAG(gSystemSaveData.flags, MOD_ROD_ATK1)) return bonus + 1;
  return bonus;
}

// エルフや改造カードでシールドブーメランの攻撃力がどれだけ上がっているかを求める
u8 Zero_CalcShieldBonus(Player* z) {
  u8 bonus = Zero_IsElfUsed(z, ELF_BOOMERAS) != 0;
  if (FLAG(gSystemSaveData.flags, MOD_SHIELD_ATK3)) return bonus + 3;
  if (FLAG(gSystemSaveData.flags, MOD_SHIELD_ATK2)) return bonus + 2;
  if (FLAG(gSystemSaveData.flags, MOD_SHIELD_ATK1)) return bonus + 1;
  return bonus;
}

// 0x08034520
// 改造カード (MOD_BEE_ATK1〜3) で攻撃力がどれだけ上がっているかを求める
u8 Zero_GetBeeAtkBoost(void) {
  if (FLAG(gSystemSaveData.flags, MOD_BEE_ATK3)) return 3;
  if (FLAG(gSystemSaveData.flags, MOD_BEE_ATK2)) return 2;
  if (FLAG(gSystemSaveData.flags, MOD_BEE_ATK1)) return 1;
  return 0;
}

// 0x0803455C
// 改造カード (MOD_ARCHIM_ATK1〜4) で攻撃力がどれだけ上がっているかを求める
u8 Zero_GetArchimAtkBoost(void) {
  if (FLAG(gSystemSaveData.flags, MOD_ARCHIM_ATK4)) return 4;
  if (FLAG(gSystemSaveData.flags, MOD_ARCHIM_ATK3)) return 3;
  if (FLAG(gSystemSaveData.flags, MOD_ARCHIM_ATK2)) return 2;
  if (FLAG(gSystemSaveData.flags, MOD_ARCHIM_ATK1)) return 1;
  return 0;
}

// サイバーエルフが効いているか, 使ったエルフ, 連れているサテライトエルフ, サイバー空間にいる間は解放済みのエルフすべてが効く
bool8 Zero_IsElfUsed(Player* z, CyberElfID elfID) {
  CyberElfID* satelites;
  if (!(gElfFlags[elfID] & ELF_FLAG_UNLOCKED)) {
    return FALSE;
  }
  satelites = ZERO_B4(z)->status.satelites;
  if (ZERO_B4(z)->inCyberSpace || (gElfFlags[elfID] & ELF_FLAG_USED) || (satelites[0] == elfID) || (satelites[1] == elfID)) {
    return TRUE;
  }
  return FALSE;
}
