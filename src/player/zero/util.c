#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "game.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "score.h"
#include "stagerun.h"
#include "weapon.h"
#include "world.h"

#define PUTITED_DAMAGE 8

void ClearZeroStatus(PlayerStatus* p) {
  p->weapons[0] = WEAPON_BUSTER, p->weapons[1] = WEAPON_SABER;
  p->element = 0;
  p->satelites[0] = ELF_NONE, p->satelites[1] = ELF_NONE;
  p->head = HEAD_CHIP_NONE, p->body = BODY_CHIP_NONE, p->foot = FOOT_CHIP_NONE;
  p->exSkill = 0;
  p->unlockedWeapon = ((1 << WEAPON_BUSTER) | (1 << WEAPON_SABER));
  p->unlockedHead = (1 << HEAD_CHIP_NONE);
  p->unlockedBody = (1 << BODY_CHIP_NONE);
  p->unlockedFoot = (1 << FOOT_CHIP_NONE);
  p->unlockedExSkill = 0;
  (p->keyConfig).keys.jump = A_BUTTON;
  (p->keyConfig).keys.dash = L_BUTTON;
  (p->keyConfig).keys.main = B_BUTTON;
  (p->keyConfig).keys.sub = R_BUTTON;
  (p->keyConfig).btnMode = BTN_MODE_TYPE_A;
  (p->keyConfig).attackMode = ATTACK_MODE_TYPE_A;
  (p->keyConfig).typeCWeapon = 0;
  p->charge[0] = 0, p->charge[1] = 0;
  p->EC = 0;
  p->subtankHP[0] = 0xFF, p->subtankHP[1] = 0xFF, p->subtankHP[2] = 0xFF, p->subtankHP[3] = 0xFF;
  p->fusions = 0;
  p->maxHP = 64;
  p->dying = FALSE;
  p->playerGameMode = GAMEMODE_NORMAL;
}

void ClearZeroStatusHard(PlayerStatus* p) {
  p->weapons[0] = WEAPON_BUSTER, p->weapons[1] = WEAPON_SABER;
  p->element = 0;
  p->satelites[0] = ELF_NONE, p->satelites[1] = ELF_NONE;
  p->head = HEAD_CHIP_NONE, p->body = BODY_CHIP_NONE, p->foot = FOOT_CHIP_NONE;
  p->exSkill = 0;
  p->unlockedWeapon = ((1 << WEAPON_BUSTER) | (1 << WEAPON_SABER));
  p->unlockedHead = (1 << HEAD_CHIP_NONE);
  p->unlockedBody = (1 << BODY_CHIP_NONE);
  p->unlockedFoot = (1 << FOOT_CHIP_NONE);
  p->unlockedExSkill = 0;
  (p->keyConfig).keys.jump = A_BUTTON;
  (p->keyConfig).keys.dash = L_BUTTON;
  (p->keyConfig).keys.main = B_BUTTON;
  (p->keyConfig).keys.sub = R_BUTTON;
  (p->keyConfig).btnMode = BTN_MODE_TYPE_A;
  (p->keyConfig).attackMode = ATTACK_MODE_TYPE_A;
  (p->keyConfig).typeCWeapon = 0;
  p->charge[0] = 0, p->charge[1] = 0;
  p->EC = 0;
  p->subtankHP[0] = 0xFF, p->subtankHP[1] = 0xFF, p->subtankHP[2] = 0xFF, p->subtankHP[3] = 0xFF;
  p->fusions = 0;
  p->maxHP = 64;
  p->dying = FALSE;
  p->playerGameMode = GAMEMODE_HARD;
}

void ClearZeroStatusUltimate(PlayerStatus* p) {
  p->weapons[0] = WEAPON_BUSTER, p->weapons[1] = WEAPON_SABER;
  p->element = 0;
  p->satelites[0] = ELF_NONE, p->satelites[1] = ELF_NONE;
  p->head = HEAD_CHIP_NONE, p->body = BODY_CHIP_NONE, p->foot = FOOT_CHIP_NONE;
  p->exSkill = 0;
  p->unlockedWeapon = ((1 << WEAPON_BUSTER) | (1 << WEAPON_SABER));
  p->unlockedHead = (1 << HEAD_CHIP_NONE) | (1 << HEAD_CHIP_AUTORECOVER) | (1 << HEAD_CHIP_AUTOCHARGE) | (1 << HEAD_CHIP_QKCHARGE);
  p->unlockedBody = (1 << BODY_CHIP_NONE);
  p->unlockedFoot = (1 << FOOT_CHIP_NONE) | (1 << FOOT_CHIP_SPLASH) | (1 << FOOT_CHIP_FROG) | (1 << FOOT_CHIP_ULTIMA);
  p->unlockedExSkill = 0;
  (p->keyConfig).keys.jump = A_BUTTON;
  (p->keyConfig).keys.dash = L_BUTTON;
  (p->keyConfig).keys.main = B_BUTTON;
  (p->keyConfig).keys.sub = R_BUTTON;
  (p->keyConfig).btnMode = BTN_MODE_TYPE_A;
  (p->keyConfig).attackMode = ATTACK_MODE_TYPE_A;
  (p->keyConfig).typeCWeapon = 0;
  p->charge[0] = 0, p->charge[1] = 0;
  p->EC = 0;
  p->subtankHP[0] = 0xFF, p->subtankHP[1] = 0xFF;
  p->subtankHP[2] = 0, p->subtankHP[3] = 0;
  p->fusions = 0;
  p->maxHP = 64;
  p->dying = FALSE;
  p->playerGameMode = GAMEMODE_ULTIMATE;
}

// 次の周回のために装備を外し, サブタンクを空にする (解禁したチップや EX スキル, キー設定は残す)
void ResetZeroStatusForNextLap(PlayerStatus* p) {
  u8 i;
  p->weapons[0] = WEAPON_BUSTER, p->weapons[1] = WEAPON_SABER;
  p->element = 0;
  p->satelites[0] = ELF_NONE, p->satelites[1] = ELF_NONE;
  p->head = HEAD_CHIP_NONE, p->body = BODY_CHIP_NONE, p->foot = FOOT_CHIP_NONE;
  p->exSkill = 0;
  p->unlockedWeapon = ((1 << WEAPON_BUSTER) | (1 << WEAPON_SABER));
  (p->keyConfig).typeCWeapon = 0;
  p->charge[0] = 0, p->charge[1] = 0;
  for (i = 0; i < 4; i++) {
    if (p->subtankHP[i] != 0xFF) {
      p->subtankHP[i] = 0;
    }
  }
  p->fusions = 0;
  p->maxHP = 64;
  p->dying = FALSE;
}

/**
 * @brief ZERO_B4(z)->status に src の内容をロードする
 * @note 0x08032240
 */
void LoadZeroStatus(Player* z, PlayerStatus* src) {
  MemCopy32(src, &ZERO_B4(z)->status, sizeof(PlayerStatus));
  (z->body).hp = 64;
}

/**
 * @brief dst に ZERO_B4(z)->status の内容を書き込む
 * @param dst 書き込み先の PlayerStatus (だいたい gGameState.save.status)
 * @note 0x08032274
 */
void StoreZeroStatus(Player* z, PlayerStatus* dst) { MemCopy32(&ZERO_B4(z)->status, dst, sizeof(PlayerStatus)); }

// 0x0803229C
void CopyPlayerMaxHPChargeOnSkipEventScene(Player* p, PlayerStatus* dst) {
  dst->maxHP = (p->body).hp;
  dst->charge[0] = ZERO_B4(p)->status.charge[0];
  dst->charge[1] = ZERO_B4(p)->status.charge[1];
}

void FUN_080322c4(PlayerStatus* status) {
  status->maxHP = 64;
  status->charge[0] = 0;
  status->charge[1] = 0;
}

static const u8 u8_ARRAY_0835e84c[3][2] = {
    {ROD_HORIZONTAL_1, ROD_HORIZONTAL_0},
    {ROD_UP_1,         ROD_UP_0        },
    {ROD_DOWN_1,       ROD_DOWN_0      },
};

// 地上でロッドを振る (second は 2 振り目か), 振り終わる前に続けて押していたら押した向きにもう一度振る, 千裂斬のコマンドなら千裂斬へ移る
void Zero_IdleSwingRod(Player* z, MotionID m, u8 second) {
  MotionID zm;
  WeaponIDu8 w[4];

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, m);
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, m);
  zm = MOTION_VALUE(z);
  if (zm != m) {
    GotoSpriteAnimation(z, m, ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (z->motion.cmdIdx > 5) {
    PlayerInput* input;
    if (Zero_Is1000Slash(z)) {
      if (second == 0) {
        ZERO_B4(z)->rodToggle = 0x10;
      } else {
        ZERO_B4(z)->rodToggle = 0x0;
      }
      ZERO_B4(z)->attackState8[1] = ROD_THOUSAND_SLASH;
      ZERO_B4(z)->attackState8[2] = 0;
      return;
    }
    if (ZERO_B4(z)->rodBufferedInputs != 0) {
      if (second == 0) {
        ZERO_B4(z)->rodToggle = 0x10;
      } else {
        ZERO_B4(z)->rodToggle = 0x0;
      }

      input = &(ZERO_B4(z)->input).pad;
      if (*input & PAD_RIGHT) SET_FACING_2(z, TRUE);
      if (*input & PAD_LEFT) SET_FACING_2(z, FALSE);
      if (*input & PAD_UP) {
        ZERO_B4(z)->attackState8[1] = u8_ARRAY_0835e84c[1][second];
      } else {
        if (*input & PAD_DOWN) {
          ZERO_B4(z)->attackState8[1] = u8_ARRAY_0835e84c[2][second];
        } else {
          ZERO_B4(z)->attackState8[1] = u8_ARRAY_0835e84c[0][second];
        }
      }

      ZERO_B4(z)->attackState8[2] = 0;
      ZERO_B4(z)->rodBufferedInputs = 0;
      return;
    }

    if (Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
      if (second == 0) {
        ZERO_B4(z)->rodToggle = 0x10;
      } else {
        ZERO_B4(z)->rodToggle = 0x0;
      }
      ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
      ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
      Zero_IdleAttack(z);
      return;
    }
  }

  if (IsSpriteAnimEnd(z)) {
    if (second == 0) {
      ZERO_B4(z)->rodToggle = 0x10;
    } else {
      ZERO_B4(z)->rodToggle = 0x0;
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
    ZERO_B4(z)->rodID = ROD_ID_NONE;
    return;
  }

  if (Zero_IsAttackOK(z, w)) {
    if (w[0] == WEAPON_ROD) {
      ZERO_B4(z)->rodBufferedInputs = 1;
    }
  }
}

// 空中でロッドを振る
void Zero_AirSwingRod(Player* z, MotionID m) {
  MotionID zm;

  ZERO_B4(z)->rodToggle = 0x10;
  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, m);
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, m);
  zm = MOTION_VALUE(z);
  if (zm != m) {
    GotoSpriteAnimation(z, m, ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if ((z->motion.cmdIdx > 5) && Zero_IsAttackOK(z, &ZERO_B4(z)->usingWeapon)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_ATTACKING;
    ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
    Zero_AirAttack(z);
    return;
  }

  if (IsSpriteAnimEnd(z)) {
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

// 地上でチャージしたロッドを振る
void Zero_IdleChargeRod(Player* z, MotionID m) {
  MotionID zm;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, m);
    ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_NONE;
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, m);
  zm = MOTION_VALUE(z);
  if (zm != m) {
    GotoSpriteAnimation(z, m, ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

// 空中でチャージしたロッドを振る
void Zero_AirChargeRod(Player* z, MotionID m) {
  MotionID zm;

  if (ZERO_B4(z)->attackState8[2] == 0) {
    SetSpriteAnimation(z, m);
    ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_NONE;
    CreateWeaponRod(z);
    ZERO_B4(z)->attackState8[2]++;
    return;
  }

  Zero_KeepMotion(z, m);
  zm = MOTION_VALUE(z);
  if (zm != m) {
    GotoSpriteAnimation(z, m, ZERO_B4(z)->motionCmdIdx, ZERO_B4(z)->motionDuration);
  }

  if (IsSpriteAnimEnd(z)) {
    if (z->mode[2] == AIR_RISE) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 2, 1);
    } else {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
    }
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    ZERO_B4(z)->rodID = ROD_ID_NONE;
  }
}

// 空中で斬り終わりの姿勢を保っているセイバーを打ち切る, ジャンプし直したときに使う
void Zero_CancelAirSaberHold(Player* z) {
  if (ZERO_B4(z)->attackState8[0] == ATTACK_STATE_ATTACKING) {
    if (ZERO_B4(z)->usingWeapon == WEAPON_SABER) {
      if (z->mode[1] == ZERO_AIR) {
        if (ZERO_B4(z)->attackState8[1] == AIR_SABER_HOLD) {
          ZERO_B4(z)->saberAction = 0xFF;
          ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
        }
      }
    }
  }
}

static inline bool32 IsCyberElfUsed(Player* p, CyberElfID id) {
  CyberElfID* satelites;
  if (gElfFlags[id] & ELF_FLAG_UNLOCKED) {
    if (gElfFlags[id] & ELF_FLAG_USED) {
      return TRUE;
    }
    satelites = (ZERO_B4(p)->status).satelites;
    if ((ZERO_B4(p)->inCyberSpace) || ((satelites[0] == id) || (satelites[1] == id))) {
      return TRUE;
    }
  }
  return FALSE;
}

void setStageElfFlags(Player* p) {
  if (IsCyberElfUsed(p, ELF_BYSE)) {
    SET_FLAG(gRunProgress.progress.flags, BYSE_ENABLED);
    SET_FLAG((&gGameState.save.progress)->flags, BYSE_ENABLED);
    SET_FLAG((&gGameState.save.savedProgress)->flags, BYSE_ENABLED);
  } else {
    CLEAR_FLAG(gRunProgress.progress.flags, BYSE_ENABLED);
    CLEAR_FLAG((&gGameState.save.progress)->flags, BYSE_ENABLED);
    CLEAR_FLAG((&gGameState.save.savedProgress)->flags, BYSE_ENABLED);
  }
  if (IsCyberElfUsed(p, ELF_DYLPHINA)) {
    SET_FLAG(gRunProgress.progress.flags, DYLPHINA_ENABLED);
  } else {
    CLEAR_FLAG(gRunProgress.progress.flags, DYLPHINA_ENABLED);
  }
  if (IsCyberElfUsed(p, ELF_PUTITE)) {
    SET_FLAG(gRunProgress.progress.flags, PUTITE_ENABLED);
  } else {
    CLEAR_FLAG(gRunProgress.progress.flags, PUTITE_ENABLED);
  }
}

// 連れて行けるエルフのうち, 手に入れてまだ使っていないものを調べる, index が 0xFF ならその数を, そうでなければ index 番目のものの系統 (0, 1, 2) を返す
u8 Zero_QueryUnusedSatelliteElves(Player* _, u8 index) {
  static const CyberElfID sSatelitableElfIDs[23] = {
      ELF_MARTINA, ELF_MILVY,  ELF_ELPHY,   ELF_SYLPHY,  ELF_RILPHY,  ELF_PUTITE,  ELF_BALETTE, ELF_MAYA,   ELF_KWAPPA,  ELF_GAMBUL,   ELF_BYSE,    ELF_DYLPHINA,
      ELF_LIZETUS, ELF_COTTUS, ELF_SHUTHAS, ELF_MALTHAS, ELF_ILETHAS, ELF_ENETHAS, ELF_BUSRAS,  ELF_SABRAS, ELF_RODERAS, ELF_BOOMERAS, ELF_CLOKKLE,
  };

  u8 i;
  u8* arr;
  u8 ctr = 0;
  if (index == 0xFF) {
    for (i = 0; i < ARRAY_COUNT(sSatelitableElfIDs); i++) {
      u8 id = sSatelitableElfIDs[i];
      if (gElfFlags[id] & ELF_FLAG_UNLOCKED) {
        if (!(gElfFlags[id] & ELF_FLAG_USED)) {
          ctr++;
        }
      }
    }
    return ctr;
  }

  for (i = 0; i < ARRAY_COUNT(sSatelitableElfIDs); i++) {
    u8 id = sSatelitableElfIDs[i];
    if ((gElfFlags[id] & (ELF_FLAG_UNLOCKED | ELF_FLAG_USED)) == ELF_FLAG_UNLOCKED) {
      if (ctr == index) {
        if (sSatelitableElfIDs[i] <= ELF_SLOPPE) return 0;
        if (sSatelitableElfIDs[i] <= ELF_ARCHIL) return 1;
        return 2;
      }
      ctr++;
    }
  }
  return 0;
}

// 落ちるときの加速度, 水の中では半分になる
s16 Zero_GetFallAcceleration(Player* z) {
  if (z->pos.y - (gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h >> 1) > gWorld.sea) {
    return PIXEL(0.125);
  }
  return PIXEL(0.25);
}

// 落ちる速さの上限, 水の中では半分になる
s16 Zero_GetMaxFallSpeed(Player* z) {
  if (z->pos.y - (gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h >> 1) > gWorld.sea) {
    return PIXEL(3.5);
  }
  return PIXEL(7);
}

// 壁ずりで落ちる速さ, 下を押していなければフロッグやクワッパで遅くなる
s16 Zero_GetWallSlideSpeed(Player* z) {
  s16 dy = PIXEL(1.5);
  if (!((ZERO_B4(z)->input).pad & PAD_DOWN)) {
    if (((ZERO_B4(z)->status).foot == FOOT_CHIP_FROG) || ((ZERO_B4(z)->status).foot == FOOT_CHIP_ULTIMA)) {
      if (IsElfUsed(z, ELF_KWAPPA) && ((ZERO_B4(z)->status).body == BODY_CHIP_LIGHT)) {
        return 0;
      }
      dy = PIXEL(0.75);
    } else if (IsElfUsed(z, ELF_KWAPPA)) {
      dy = PIXEL(0.75);
    }
  }

  if (z->pos.y - (gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h >> 1) > gWorld.sea) {
    if (dy == PIXEL(0.75)) {
      return PIXEL(0.375);
    } else {
      return PIXEL(0.75);
    }
  }
  return dy;
}

s16 CalcDx(Player* z) {
  s16 dx;

  if ((ZERO_B4(z)->input).raw & KEY_EVENT) {
    return PIXEL(2);
  }

  dx = PIXEL(2);
  if (((ZERO_B4(z)->status).foot == FOOT_CHIP_QUICK) || ((ZERO_B4(z)->status).foot == FOOT_CHIP_ULTIMA) || (IsElfUsed(z, ELF_BALETTE))) {
    dx = PIXEL(2.5);
  }

  if (ZERO_B4(z)->slowdown != 0) {
    return Q8_MUL_FLOOR(dx, (s32)(0x100 - ZERO_B4(z)->slowdown)) >> ZERO_B4(z)->antlion;
  } else {
    return dx >> ZERO_B4(z)->antlion;
  }
}

s16 CalcMaxWalkSpeed(Player* z) {
  if ((ZERO_B4(z)->input).raw & KEY_EVENT) {
    return PIXEL(2);
  }

  if (ZERO_B4(z)->slowdown != 0) {
    return ((0x100 - ZERO_B4(z)->slowdown) >> 1) >> ZERO_B4(z)->antlion;
  } else {
    return PIXEL(0.5) >> ZERO_B4(z)->antlion;
  }
}

s16 GetDashSpeed(Player* z) {
  if ((ZERO_B4(z)->input).raw & KEY_EVENT) {
    return PIXEL(3.5);
  }

  if (ZERO_B4(z)->slowdown != 0) {
    return (((0x100 - ZERO_B4(z)->slowdown) * 7) >> 1) >> ZERO_B4(z)->antlion;
  } else {
    return PIXEL(3.5) >> ZERO_B4(z)->antlion;
  }
}

// ジャンプ始めの上昇速度を取得
s16 Zero_GetJumpPower(Player* z) {
  if (ZERO_B4(z)->slowdown != 0) return (0x100 - ZERO_B4(z)->slowdown) * 5;
  return PIXEL(5);
}

// 2 段ジャンプの踏み切りの上向きの速さ
s16 Zero_GetDoubleJumpPower(Player* z) {
  if (ZERO_B4(z)->slowdown != 0) return (0x100 - ZERO_B4(z)->slowdown) * 4;
  return PIXEL(4);
}

// 壁ジャンプの踏み切りの上向きの速さ
s16 Zero_GetWallJumpPower(Player* z) {
  if (ZERO_B4(z)->slowdown != 0) return ((0x100 - ZERO_B4(z)->slowdown) * 19) >> 2;
  return PIXEL(4.75);
}

s16 GetRodJumpPower(Player* z) {
  if (ZERO_B4(z)->slowdown != 0) return (0x100 - ZERO_B4(z)->slowdown) * 7;
  return PIXEL(7);
}

// 龍炎刃の踏み切りの上向きの速さ
s16 Zero_GetSplitHeavensPower(Player* z) {
  if (ZERO_B4(z)->slowdown != 0) return ((0x100 - ZERO_B4(z)->slowdown) * 9) >> 1;
  return PIXEL(4.5);
}

// 炎属性の龍炎刃の踏み切りの上向きの速さ, 炎属性でないときより高く上がる
s16 Zero_GetFlameSplitHeavensPower(Player* z) {
  if (ZERO_B4(z)->slowdown != 0) return ((0x100 - ZERO_B4(z)->slowdown) * 21) >> 2;
  return PIXEL(5.25);
}

s16 GetSplitHeavenSpeed(Player* z) {
  s32 v;
  if (ZERO_B4(z)->slowdown != 0) {
    v = ZERO_B4(z)->slowdown;
    v = 0x100 - v;
    return v;
  }
  return PIXEL(1);
}

// 0x08032C84
bool8 IsElfUsed(Player* z, CyberElfID id) { return IsCyberElfUsed(z, id); }

u8 GetZeroColor(Player* z) {
  u8 c = (ZERO_B4(z)->status).playerGameMode;
  if (c == GAMEMODE_ULTIMATE) return BODY_CHIP_ULTIMA;
  if (c == GAMEMODE_HARD) return BODY_CHIP_PROTO;
  return (ZERO_B4(z)->status).body;
}

void InstantlyKilling(Player* z) {
  if ((z->body).hp != 0) {
    if (((z->body).invincibleTime == 0) || (ZERO_B4(z)->damagedThisFrame != 0)) {
      if (IsElfUsed(z, ELF_PUTITE)) {
        if (FLAG(gSystemSaveData.flags, MOD_DAMAGE_50P)) {
          MissionScore_AddDamage(PUTITED_DAMAGE / 2);
          Hitbox_ApplySpikeDamage(&z->body, PUTITED_DAMAGE / 2);
        } else {
          MissionScore_AddDamage(PUTITED_DAMAGE);
          Hitbox_ApplySpikeDamage(&z->body, PUTITED_DAMAGE);
        }
      } else {
        (z->body).hp = 0;
      }
      ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
      z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
    }
  }
}

// bodyShape ごとの地形判定の箱, x / y は足元 (pos) から箱の中心へのずれ, w / h は幅と高さ
// clang-format off
const Rect gZeroTerrainBoxes[BODY_SHAPE_COUNT] = {
    [BODY_SHAPE_STAND]   = {-PIXEL(1), -PIXEL(15), PIXEL(15), PIXEL(30)},
    [BODY_SHAPE_DASH]    = {-PIXEL(2), -PIXEL(11), PIXEL(26), PIXEL(22)},
    [BODY_SHAPE_WALL]    = {-PIXEL(7), -PIXEL(15), PIXEL(14), PIXEL(30)},
    [BODY_SHAPE_SHADOW]  = {-PIXEL(2), -PIXEL(11), PIXEL(26), PIXEL(22)},
    [BODY_SHAPE_DOOR_2D] = {-PIXEL(1), -PIXEL(15), PIXEL(15), PIXEL(30)},
    [BODY_SHAPE_DOOR_3D] = {-PIXEL(2), -PIXEL(15), PIXEL(26), PIXEL(30)},
};
// clang-format on

const HitboxDef gZeroHitboxDefs[BODY_SHAPE_COUNT] = {
    [BODY_SHAPE_STAND] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3,
                          bindFlags : 0x04,
                          remaining : 0,
                          range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
                          },
    [BODY_SHAPE_DASH] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3,
                          bindFlags : 0x04,
                          remaining : 0,
                          range : {-PIXEL(2), -PIXEL(10), PIXEL(26), PIXEL(22)},
                          },
    [BODY_SHAPE_WALL] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3,
                          bindFlags : 0x04,
                          remaining : 0,
                          range : {-PIXEL(7), -PIXEL(15), PIXEL(16), PIXEL(30)},
                          },
    [BODY_SHAPE_SHADOW] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3,
                          remaining : 0,
                          layer : {noDamage : 0xFFFFFFFF},
                          range : {-PIXEL(2), -PIXEL(10), PIXEL(26), PIXEL(22)},
                          },
    [BODY_SHAPE_DOOR_2D] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3,
                          remaining : 0,
                          layer : {noDamage : 0xFFFFFFFF},
                          range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
                          },
    [BODY_SHAPE_DOOR_3D] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3,
                          remaining : 0,
                          layer : {noDamage : 0xFFFFFFFF},
                          range : {-PIXEL(2), -PIXEL(14), PIXEL(26), PIXEL(30)},
                          },
};

// Unused (For Z2 Proto Form?)
const HitboxDef gZeroProtoHitboxDefs[BODY_SHAPE_COUNT] = {
    [BODY_SHAPE_STAND] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3 | HARDNESS_WEAK,
                          bindFlags : 0x04,
                          remaining : 0,
                          range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
                          },
    [BODY_SHAPE_DASH] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3 | HARDNESS_WEAK,
                          bindFlags : 0x04,
                          remaining : 0,
                          range : {-PIXEL(2), -PIXEL(10), PIXEL(26), PIXEL(22)},
                          },
    [BODY_SHAPE_WALL] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3 | HARDNESS_WEAK,
                          bindFlags : 0x04,
                          remaining : 0,
                          range : {-PIXEL(7), -PIXEL(15), PIXEL(16), PIXEL(30)},
                          },
    [BODY_SHAPE_SHADOW] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3 | HARDNESS_WEAK,
                          remaining : 0,
                          layer : {noDamage : 0xFFFFFFFF},
                          range : {-PIXEL(2), -PIXEL(10), PIXEL(26), PIXEL(22)},
                          },
    [BODY_SHAPE_DOOR_2D] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3 | HARDNESS_WEAK,
                          remaining : 0,
                          layer : {noDamage : 0xFFFFFFFF},
                          range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
                          },
    [BODY_SHAPE_DOOR_3D] = {
                          kind : HITBOX_HURT,
                          faction : FACTION_ALLY,
                          role : ROLE_PLAYER,
                          damage : 0,
                          attr : {hurtMask : 0xFFFFFFFF},
                          hitzone : 1,
                          hardness : HARDNESS_B3 | HARDNESS_WEAK,
                          remaining : 0,
                          layer : {noDamage : 0xFFFFFFFF},
                          range : {-PIXEL(2), -PIXEL(14), PIXEL(26), PIXEL(30)},
                          },
};
