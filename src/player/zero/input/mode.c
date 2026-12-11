#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/collision.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

static void Zero_HandleIdleInput(Player* z);
static void Zero_HandleWalkInput(Player* z);
static void Zero_HandleDashInput(Player* z);

// 地上の入力, 立ち, 歩き, ダッシュごとに分ける
void Zero_HandleGroundInput(Player* z) {
  static const PlayerFunc sGroundInputHandlers[] = {
      [GROUND_IDLE] = Zero_HandleIdleInput,
      [GROUND_WALK] = Zero_HandleWalkInput,
      [GROUND_DASH] = Zero_HandleDashInput,
  };
  (sGroundInputHandlers[z->mode[2]])(z);
}

// 0x08029AC4
// 立っているときの入力, 扉, 会話, ジャンプ, ダッシュ, 歩き, はしごへ移る
static void Zero_HandleIdleInput(Player* z) {
  if (ZERO_B4(z)->isAreaChange) {
    z->mode[1] = ZERO_DOOR_2D, z->mode[2] = DOOR_2D_START, z->mode[3] = 0;
    return;
  }

  // 武器のモーション中で動けない間は何もしない
  if (ZERO_B4(z)->cannotMove) return;

  // ↑ だけで扉に入る, 人と話す, 転送装置に乗る
  if ((z->body.status & BODY_STATUS_DOOR) && ((ZERO_B4(z)->input.pad & (PAD_RIGHT | PAD_LEFT | PAD_UP_NEW)) == PAD_UP_NEW)) {
    z->mode[1] = ZERO_DOOR_3D, z->mode[2] = DOOR_3D_START, z->mode[3] = 0;
    return;
  }
  if ((z->body.status & BODY_STATUS_CHAT) && (ZERO_B4(z)->input.pad & PAD_UP_NEW)) {
    z->mode[1] = ZERO_TALK, z->mode[2] = TALK_STEP_0, z->mode[3] = 0;
    return;
  }
  if ((z->body.status & BODY_STATUS_TELEPORTAL) && (ZERO_B4(z)->input.pad & PAD_UP_NEW)) {
    z->mode[1] = ZERO_TELEPORT, z->mode[2] = TELEPORT_STEP_0, z->mode[3] = TELEPORT_STEP_1;
    return;
  }

  if (ZERO_B4(z)->input.pad & PAD_JUMP_NEW) {
    // ↓ + ジャンプですり抜け床を降りる
    if ((ZERO_B4(z)->input.pad & PAD_DOWN) && Player_IsOnSoftPlatform(z, &gZeroTerrainBoxes[BODY_SHAPE_STAND], FALSE)) {
      ZERO_B4(z)->softPlatform = TRUE;
      ZERO_B4(z)->softPlatformY = z->pos.y + PIXEL(13);
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
      return;
    }
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = NORMAL_JUMP;
    return;
  }

  if (!ZERO_B4(z)->cannotDash && (ZERO_B4(z)->input.pad & PAD_DASH_NEW) && Player_CanGroundDash(z, &gZeroTerrainBoxes[BODY_SHAPE_DASH])) {
    z->mode[2] = GROUND_DASH, z->mode[3] = DASH_STEP_0;
    return;
  }

  if (ZERO_B4(z)->input.pad & (PAD_RIGHT | PAD_LEFT)) {
    z->mode[2] = GROUND_WALK, z->mode[3] = WALK_STEP_0;
    return;
  }

  // シールドで防御している間ははしごに掴まらない
  if (ZERO_B4(z)->shieldGuardID != SHIELD_GUARD_NONE) {
    return;
  }

  // ↓ で足元のはしごを下り, ↑ ではしごを上る
  if (ZERO_B4(z)->input.pad & PAD_DOWN) {
    if (Player_TryLadderDown(z, &gZeroTerrainBoxes[BODY_SHAPE_STAND], FALSE) == 2) {
      z->mode[1] = ZERO_LADDER, z->mode[2] = LADDER_DOWN, z->mode[3] = LADDER_DOWN_STEP_0;
    }
  } else if (ZERO_B4(z)->input.pad & PAD_UP) {
    if (Player_TryLadderUp(z, &gZeroTerrainBoxes[BODY_SHAPE_STAND], FALSE)) {
      z->mode[1] = ZERO_LADDER, z->mode[2] = LADDER_UP, z->mode[3] = LADDER_UP_STEP_0;
    }
  }
}

// 0x08029C60
// 歩いているときの入力, ジャンプ, ダッシュへ移り, 左右を離したら止まる
static void Zero_HandleWalkInput(Player* z) {
  if (ZERO_B4(z)->isAreaChange) {
    z->mode[1] = ZERO_DOOR_2D, z->mode[2] = DOOR_2D_START, z->mode[3] = 0;
    return;
  }

  if (ZERO_B4(z)->cannotMove) return;

  if (ZERO_B4(z)->input.pad & PAD_JUMP_NEW) {
    // ↓ + ジャンプですり抜け床を降りる
    if ((ZERO_B4(z)->input.pad & PAD_DOWN) && Player_IsOnSoftPlatform(z, &gZeroTerrainBoxes[BODY_SHAPE_STAND], FALSE)) {
      ZERO_B4(z)->softPlatform = TRUE;
      ZERO_B4(z)->softPlatformY = z->pos.y + PIXEL(13);
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
      return;
    }
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = NORMAL_JUMP;
    return;
  }

  if (!ZERO_B4(z)->cannotDash && (ZERO_B4(z)->input.pad & PAD_DASH_NEW) && Player_CanGroundDash(z, &gZeroTerrainBoxes[BODY_SHAPE_DASH])) {
    z->mode[2] = GROUND_DASH, z->mode[3] = DASH_STEP_0;
    return;
  }

  // 左右を離したら止まる
  if (!(ZERO_B4(z)->input.pad & (PAD_RIGHT | PAD_LEFT))) {
    z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
  }
}

// 0x08029D34
// ダッシュしているときの入力, ジャンプへ移り, ダッシュのボタンを離したら歩きか立ちに戻る
static void Zero_HandleDashInput(Player* z) {
  if (ZERO_B4(z)->isAreaChange) {
    z->mode[1] = ZERO_DOOR_2D, z->mode[2] = DOOR_2D_START, z->mode[3] = 0;
    return;
  }

  if (ZERO_B4(z)->cannotMove) return;

  if (ZERO_B4(z)->input.pad & PAD_JUMP_NEW) {
    // ↓ + ジャンプですり抜け床を降りる
    if ((ZERO_B4(z)->input.pad & PAD_DOWN) && Player_IsOnSoftPlatform(z, &gZeroTerrainBoxes[BODY_SHAPE_DASH], FALSE)) {
      ZERO_B4(z)->softPlatform = TRUE;
      ZERO_B4(z)->softPlatformY = z->pos.y + PIXEL(13);
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
      return;
    }
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = NORMAL_JUMP;
    return;
  }

  // ダッシュのボタンを離したら, 左右を押していれば歩き, いなければ立ちに戻る
  if (ZERO_B4(z)->input.pad & PAD_DASH) {
    return;
  }
  if (ZERO_B4(z)->input.pad & (PAD_RIGHT | PAD_LEFT)) {
    z->mode[2] = GROUND_WALK, z->mode[3] = WALK_STEP_0;
    return;
  }
  z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
}

// 空中の入力, 空中ジャンプ, はしごへの掴まり, 上昇から落下への切り替え, 壁への張り付き
void Zero_HandleAirInput(Player* z) {
  if (ZERO_B4(z)->isAreaChange) {
    z->mode[1] = ZERO_DOOR_2D, z->mode[2] = DOOR_2D_START, z->mode[3] = 0;
    return;
  }

  // 落下の最後の段階 (着地) では何もしない
  if ((z->mode[2] == AIR_FALL) && (z->mode[3] == JUMP_FALL_STEP_2)) {
    return;
  }

  // ジャンプのボタンで壁蹴り, スプラッシュジャンプ, 2 段ジャンプ (リコイルロッドと龍炎刃のジャンプの最中はできない)
  if ((ZERO_B4(z)->input.pad & PAD_JUMP_NEW) && (z->mode[3] < ROD_JUMP)) {
    u8 wall = Player_CheckWallJump(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
    if (wall) {
      if (ZERO_B4(z)->shadow != NULL) {
        ZERO_B4(z)->shadow->work[1] = 1;
        ZERO_B4(z)->shadow = NULL;
      }

      // 蹴った壁と反対を向いて壁蹴り
      SET_FACING_2(z, wall - 1);
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = WALL_JUMP;
      Zero_CancelAirSaberHold(z);
      return;
    }

    // スプラッシュジャンプ (水面を蹴る)
    if (((ZERO_B4(z)->status.foot == FOOT_CHIP_SPLASH) || (ZERO_B4(z)->status.foot == FOOT_CHIP_ULTIMA)) && ZERO_B4(z)->canSplashJump) {
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = NORMAL_JUMP;
      Zero_CancelAirSaberHold(z);
      return;
    }

    // 2 段ジャンプ (イベント中はできない)
    if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && ((ZERO_B4(z)->status.foot == FOOT_CHIP_DOUBLE) || (ZERO_B4(z)->status.foot == FOOT_CHIP_ULTIMA)) && !ZERO_B4(z)->airJumped) {
      ZERO_B4(z)->airJumped = TRUE;
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = DOUBLE_JUMP;
      Zero_CancelAirSaberHold(z);
      return;
    }
  }

  if ((ZERO_B4(z)->input.pad & PAD_UP) && Player_TryLadderUp(z, &gZeroTerrainBoxes[BODY_SHAPE_STAND], FALSE)) {
    z->mode[1] = ZERO_LADDER, z->mode[2] = LADDER_UP, z->mode[3] = LADDER_UP_STEP_0;
    return;
  }

  if (z->mode[2] == AIR_RISE) {
    // ジャンプボタンを離すと落下に移る, リコイルロッドと龍炎刃のジャンプは離しても上がりきる
    if (!((z->mode[3] == ROD_JUMP) || (z->mode[3] == SPLIT_HEAVENS_JUMP)) && !(ZERO_B4(z)->input.pad & PAD_JUMP)) {
      z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
    }
  } else if (z->mode[2] == AIR_FALL) {
    // 落ちている間に壁に触れたら張り付く
    if (Player_CanWallSlide(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE)) {
      z->mode[1] = ZERO_WALL, z->mode[2] = WALL_START;
    }
  }
}

// 0x08029F74
// 壁に張り付いているときの入力, ジャンプで壁蹴りし, 壁から離れたら落ちる
void Zero_HandleWallInput(Player* z) {
  MotionID m;
  bool8 against;

  if (ZERO_B4(z)->isAreaChange) {
    z->mode[1] = ZERO_DOOR_2D, z->mode[2] = DOOR_2D_START, z->mode[3] = 0;
    return;
  }

  if (ZERO_B4(z)->input.pad & PAD_JUMP_NEW) {
    Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_JUMP, z->mode[3] = WALL_JUMP;
    Zero_CancelAirSaberHold(z);
    return;
  }

  // 壁に接して壁の方へ押している間は張り付いたまま
  against = Player_IsAgainstWall(z, &gZeroTerrainBoxes[BODY_SHAPE_WALL], FALSE);
  if (against && Player_IsForwardPressed(z, &gZeroTerrainBoxes[BODY_SHAPE_WALL], FALSE)) {
    return;
  }

  // 壁から手を離すときは, 壁から 8 ピクセル離してから押し出す
  if (against == TRUE) {
    if (z->flags & X_FLIP) {
      z->pos.x += PIXEL(8);
    } else {
      z->pos.x -= PIXEL(8);
    }
    Player_PushOutOfWall(z, &gZeroTerrainBoxes[BODY_SHAPE_STAND], FALSE);
  }

  // 壁ずりのスプライトは壁と反対を向いているので, 向きを戻してから落ちる (張り付いたばかりでまだ向きを変えていなければそのまま)
  m = MOTION_VALUE(z);
  if (m == MOTION(CM005_ZERO_WALL, 0)) {
    if (z->motion.cmdIdx >= 3) {
      SET_FACING_2(z, !(z->flags & X_FLIP));
    }
  } else {
    SET_FACING_2(z, !(z->flags & X_FLIP));
  }
  z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
}

// 0x0802A0DC
// はしごにつかまっているときの入力, ジャンプで手を離し, 上りと下りを切り替える
void Zero_HandleLadderInput(Player* z) {
  PlayerInput key = ZERO_B4(z)->input.pad;

  // ↑ を押さずにジャンプを押すと手を離して落ちる, 下り始めならすり抜け床をすり抜ける
  if ((key & (PAD_JUMP_NEW | PAD_UP)) == PAD_JUMP_NEW) {
    if ((z->mode[2] == LADDER_DOWN) && (z->mode[3] < LADDER_DOWN_STEP_2)) {
      ZERO_B4(z)->softPlatform = TRUE;
      ZERO_B4(z)->softPlatformY = z->pos.y + PIXEL(13);
    }
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
    return;
  }

  if (ZERO_B4(z)->cannotMove) return;

  // 上り始めに ↓ を押すと下りに, 下りの途中で ↑ を押すと上りに切り替える
  if (z->mode[2] == LADDER_UP) {
    if ((key & PAD_DOWN) && (z->mode[3] == LADDER_UP_STEP_1)) {
      z->mode[2] = LADDER_DOWN, z->mode[3] = LADDER_DOWN_STEP_0;
    }
  } else if ((key & PAD_UP) && (z->mode[3] == LADDER_DOWN_STEP_2)) {
    z->mode[2] = LADDER_UP, z->mode[3] = LADDER_UP_STEP_0;
  }
}

void Zero_HandleDamagedInput(Player* z) {}

void Zero_HandleDoor2DInput(Player* z) {}

void Zero_HandleDoor3DInput(Player* z) {}

void Zero_HandleBindedInput(Player* z) {}

void Zero_HandleFloatInput(Player* z) {}

void Zero_HandleTalkInput(Player* z) {}

void Zero_HandleTeleportInput(Player* z) {}

void Zero_HandleCyberInput(Player* z) {}
