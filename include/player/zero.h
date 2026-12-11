#ifndef __INCLUDE_PLAYER_ZERO_H__
#define __INCLUDE_PLAYER_ZERO_H__

#include "hitbox.h"
#include "player.h"
#include "player/zero_mode.h"
#include "types.h"

enum WeaponCharge {
  NO_CHARGE,
  SEMI_CHARGE,
  FULL_CHARGE,
};

// シールドの入力処理で, アルティメットモードのコマンドを見てチャージの段階を決める (↓→ ならフルチャージ, →↓ ならサーキュラシールド)
// メインとサブの分岐の両方に置く, 分岐ごとに展開されたものを相互ジャンプがまとめた形が原典と一致する
#define CHECK_SHIELD_COMMAND(z, b4, charge, orbitCmd)                                                                           \
  {                                                                                                                             \
    if ((ZERO_B4D(z).input).cmdDownForward.step == COMMAND_STEP_DONE) {                                                         \
      (charge) = FULL_CHARGE;                                                                                                   \
    }                                                                                                                           \
    if ((((b4)->status).exSkill & (1 << EXSKILL_ID_ORBIT)) && ((ZERO_B4D(z).input).cmdForwardDown.step == COMMAND_STEP_DONE)) { \
      (charge) = FULL_CHARGE;                                                                                                   \
      (orbitCmd) = TRUE;                                                                                                        \
    }                                                                                                                           \
  }

// CHECK_SHIELD_COMMAND のはしご版, コマンドが成立したらその向きに振り向く
#define CHECK_SHIELD_COMMAND_TURN(z, charge, orbitCmd)                                                                                \
  {                                                                                                                                   \
    if ((ZERO_B4D(z).input).cmdDownForward.step == COMMAND_STEP_DONE) {                                                               \
      SET_FACING_2(z, (ZERO_B4D(z).input).cmdDownForward.isDirRight);                                                                 \
      (charge) = FULL_CHARGE;                                                                                                         \
    }                                                                                                                                 \
    if (((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_ORBIT)) && ((ZERO_B4D(z).input).cmdForwardDown.step == COMMAND_STEP_DONE)) { \
      SET_FACING_2(z, (ZERO_B4D(z).input).cmdForwardDown.isDirRight);                                                                 \
      (charge) = FULL_CHARGE;                                                                                                         \
      (orbitCmd) = TRUE;                                                                                                              \
    }                                                                                                                                 \
  }

void Zero_UpdateGround(Player* z);
void Zero_UpdateAir(Player* z);
void Zero_UpdateWall(Player* z);
void Zero_UpdateLadder(Player* z);
void Zero_UpdateDamaged(Player* z);
void Zero_KnockBack(Player* z);
void Zero_StartDeath(Player* z);
void Zero_UpdateDoor2D(Player* z);
void Zero_UpdateDoor3D(Player* z);
void Zero_UpdateBinded(Player* z);
void Zero_UpdateFloat(Player* z);
void Zero_UpdateTalk(Player* z);
void Zero_UpdateTeleport(Player* z);
void Zero_UpdateCyberDoor(Player* z);

void Zero_IdleAttack(Player* z);
void Zero_AirAttack(Player* z);
void Zero_WallAttack(Player* z);
void Zero_LadderAttack(Player* z);

void Zero_IdleOnSaber(Player* z);
void Zero_IdleChargeSaber(Player* z);
void Zero_IdleOnRod(Player* z);
void Zero_IdleOnShield(Player* z);
void Zero_IdleShieldThrow(Player* z);
void Zero_IdleShieldSweep(Player* z);
void Zero_IdleOrbitShield(Player* z);

bool8 Zero_Is1000Slash(Player* z);
bool8 Zero_IsElfUsed(Player* z, CyberElfID elfID);

u8 Zero_CountRodButton(Player* z, bool8 isSubWeapon);
bool8 Zero_IsButtonMashed(Player* z);
// Zero_IsAttackOK の戻り値
typedef enum {
  ATTACK_INPUT_NONE = 0,         // 攻撃しない
  ATTACK_INPUT_PRESSED = 1,      // 武器のボタンを押した瞬間
  ATTACK_INPUT_SHIELD_HOLD = 2,  // シールドのボタンをチャージ中に押し続けている, シールドを構える
} ZeroAttackInput;

u8 Zero_IsAttackOK(Player* z, WeaponIDu8* w);
void Zero_KeepMotion(Player* z, MotionID m);
void Zero_HandleInput(Player* z);
void Zero_ClearInputHistory(Player* z);
void Zero_UpdateKeyInput(Player* z);

extern const Rect gZeroTerrainBoxes[BODY_SHAPE_COUNT];
extern const HitboxDef gZeroHitboxDefs[BODY_SHAPE_COUNT];

void ClearZeroStatus(PlayerStatus*);
void ClearZeroStatusHard(PlayerStatus*);
void ClearZeroStatusUltimate(PlayerStatus*);
void ResetZeroStatusForNextLap(PlayerStatus*);
void LoadZeroStatus(Player* z, PlayerStatus* status);
void StoreZeroStatus(Player* z, PlayerStatus* status);
void CopyPlayerMaxHPChargeOnSkipEventScene(Player* p, PlayerStatus* status);
void FUN_080322c4(PlayerStatus*);
void Zero_IdleSwingRod(Player* z, MotionID m, u8 second);
void Zero_AirSwingRod(Player* z, MotionID m);
void Zero_IdleChargeRod(Player* z, MotionID m);
void Zero_AirChargeRod(Player* z, MotionID m);
void Zero_CancelAirSaberHold(Player*);
void setStageElfFlags(Player*);
u8 Zero_QueryUnusedSatelliteElves(Player* _, u8 index);
s16 Zero_GetFallAcceleration(Player*);
s16 Zero_GetMaxFallSpeed(Player*);
s16 Zero_GetWallSlideSpeed(Player*);
s16 CalcDx(Player*);
s16 CalcMaxWalkSpeed(Player*);
s16 GetDashSpeed(Player*);
s16 Zero_GetJumpPower(Player*);
s16 Zero_GetDoubleJumpPower(Player*);
s16 Zero_GetWallJumpPower(Player*);
s16 GetRodJumpPower(Player*);
s16 Zero_GetSplitHeavensPower(Player*);
s16 Zero_GetFlameSplitHeavensPower(Player*);
s16 GetSplitHeavenSpeed(Player*);
bool8 IsElfUsed(Player*, CyberElfID);
u8 GetZeroColor(Player*);
void InstantlyKilling(Player*);
u8 Zero_GetWeaponCharge(Player* player, bool8 isSubWeapon);

#endif  // __INCLUDE_PLAYER_ZERO_H__
