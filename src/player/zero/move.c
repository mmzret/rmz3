#include "global.h"
#include "graphics/object.h"
#include "motion.h"
#include "player.h"
#include "player/collision.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "progress.h"
#include "sound.h"
#include "stage/twilight_desert.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/after_image.h"
#include "vfx/player.h"
#include "weapon.h"
#include "world.h"

void CreateCyberSpaceElf(Coords32* c, u8 category, u8 orbit);

void CreateTiunTiun(s32 x, s32 y, bool8 repeat);

static void Zero_Idle(Player*);
static void Zero_Walk(Player*);
static void Zero_Dash(Player*);

// 地上にいる間の処理, オートリカバリーの回復, 地形からの押し出し, 足場がなくなったら落下へ移る
void Zero_UpdateGround(Player* z) {
  static const PlayerFunc sGroundUpdates[] = {
      [GROUND_IDLE] = Zero_Idle,
      [GROUND_WALK] = Zero_Walk,
      [GROUND_DASH] = Zero_Dash,
  };
  TileAttr attr;

  // オートリカバリー, 地上で立ち止まって何も押さずにいると一定時間ごとにライフが回復する
  if ((z->mode[2] == GROUND_IDLE) && (ZERO_B4(z)->prevMode == ZERO_GROUND) && ((z->body).hp < Player_GetMaxHP(z)) && (ZERO_B4(z)->status.head == HEAD_CHIP_AUTORECOVER)) {
    if (ZERO_B4(z)->attackState8[0] == ATTACK_STATE_ATTACKING) {
      ZERO_B4(z)->idleFrame = 0;
    }
    if (!(ZERO_B4(z)->input.raw & KEY_EVENT)) {
      ZERO_B4(z)->idleFrame++;
    }
    // アブゾーバとスパイクを一緒に付けていると待ちが半分になる (隠しアビリティのリカバリー高速化)
    if ((ZERO_B4(z)->status.body == BODY_CHIP_ABSORBER) && (ZERO_B4(z)->status.foot == FOOT_CHIP_SPIKE)) {
      if (ZERO_B4(z)->idleFrame > 96) {
        gLifeRecoverAmount += 4;
        ZERO_B4(z)->idleFrame = 0;
      }
    } else if (ZERO_B4(z)->idleFrame > 192) {
      gLifeRecoverAmount += 4;
      ZERO_B4(z)->idleFrame = 0;
    }
  } else {
    ZERO_B4(z)->idleFrame = 0;
  }

  VELOCITY(z)->y = 0;
  ZERO_B4(z)->airJumped = FALSE;
  ZERO_B4(z)->onGround = TRUE;
  (sGroundUpdates[z->mode[2]])(z);

  if ((((gWorld.map.id & 0x7F) == ST_TWILIGHT_DESERT) && TwilightDesert_IsSandShifting()) || (ZERO_B4(z)->quicksandTimer != 0)) {
    Player_PushOutOfQuicksand(z, gZeroTerrainBoxes);
  }

  z->pos.x += VELOCITY(z)->x;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], 0);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], 1);
  Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], 0);

  // 足場がなくなったら落ちる, 歩いていたらその向きへの速さを持ったまま落ちる
  attr = Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (attr == 0) {
    if (z->mode[2] == GROUND_WALK) {
      VELOCITY(z)->x = (z->flags & X_FLIP) ? CalcDx(z) : -CalcDx(z);
    }
    z->mode[1] = ZERO_AIR;
    z->mode[2] = AIR_FALL;
    z->mode[3] = JUMP_FALL_STEP_0;
  }
}

static void Zero_IdleStep0(Player*);
static void Zero_IdleStep1(Player*);

static void Zero_Idle(Player* z) {
  static const PlayerFunc sIdleSteps[] = {
      [IDLE_STEP_0] = Zero_IdleStep0,
      [IDLE_STEP_1] = Zero_IdleStep1,
  };
  (sIdleSteps[z->mode[3]])(z);
}

// 立ち始め, ダッシュから止まったときはダッシュの止まるモーションにし, 残像を消す
static void Zero_IdleStep0(Player* z) {
  if ((ZERO_B4(z)->prevBodyShape == BODY_SHAPE_DASH) || (ZERO_B4(z)->prevBodyShape == BODY_SHAPE_SHADOW)) {
    SetSpriteAnimation(z, MOTION(CM003_ZERO_DASH, 1));
  } else {
    SetSpriteAnimation(z, Player_GetDefaultMotion(z));
  }

  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  z->mode[3] = IDLE_STEP_1;
  Zero_IdleStep1(z);
}

// 立っている間の処理, ライフに応じて息切れのモーションを切り替え, 滑る床では少しずつ止まる
static void Zero_IdleStep1(Player* z) {
  bool8 isIdle = TRUE;
  MotionID m = MOTION_VALUE(z);

  // ダッシュの止まるモーションが終わるまで待ち, 終わったら立ちのモーションにする
  if (m == MOTION(CM003_ZERO_DASH, 1)) {
    if (IsSpriteAnimEnd(z)) {
      SetSpriteAnimation(z, Player_GetDefaultMotion(z));
    } else {
      isIdle = FALSE;
    }
  }

  // ライフが減ったら息切れのモーションにし, 回復したら戻す
  if (isIdle) {
    if ((ZERO_B4(z)->status).dying) {
      if ((z->body).hp > 7) {
        (ZERO_B4(z)->status).dying = FALSE;
        SetSpriteAnimation(z, Player_GetDefaultMotion(z));
      }
    } else if ((z->body).hp < 3) {
      (ZERO_B4(z)->status).dying = TRUE;
      SetSpriteAnimation(z, Player_GetDefaultMotion(z));
    }
  }

  // 滑る床では少しずつ止まり, そうでなければすぐ止まる
  if (ZERO_B4(z)->slip) {
    if (VELOCITY(z)->x > 0) {
      VELOCITY(z)->x -= PIXEL(0.063);
      if (VELOCITY(z)->x < 0) VELOCITY(z)->x = 0;
    } else if (VELOCITY(z)->x < 0) {
      VELOCITY(z)->x += PIXEL(0.063);
      if (VELOCITY(z)->x > 0) VELOCITY(z)->x = 0;
    }
  } else {
    VELOCITY(z)->x = 0;
  }
}

static void Zero_WalkStep0(Player*);
static void Zero_WalkStep1(Player*);
static void Zero_WalkStep2(Player*);

static void Zero_Walk(Player* z) {
  static const PlayerFunc sWalkSteps[] = {
      [WALK_STEP_0] = Zero_WalkStep0,
      [WALK_STEP_1] = Zero_WalkStep1,
      [WALK_STEP_2] = Zero_WalkStep2,
  };
  (sWalkSteps[z->mode[3]])(z);
}

// 歩き始め, 止まっていたら走りのモーションを頭から, 動いていたら途中から始める
static void Zero_WalkStep0(Player* z) {
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  if (VELOCITY(z)->x == 0) {
    SetSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0));
    z->mode[3] = WALK_STEP_1;
    Zero_WalkStep1(z);
  } else {
    GotoSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0), 1, 4);
    z->mode[3] = WALK_STEP_2;
    Zero_WalkStep2(z);
  }
}

static void Zero_WalkStep1(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if ((m != MOTION(CM002_ZERO_RUN, 0)) || (z->motion.duration < 2)) {
    z->mode[3] = WALK_STEP_2;
  }

  // 押している方を向いて歩く, 滑る床では少しずつ速くなる
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    SET_FACING_2(z, FALSE);
    if (ZERO_B4(z)->slip) {
      VELOCITY(z)->x -= PIXEL(0.125);
      if (VELOCITY(z)->x < -CalcMaxWalkSpeed(z)) VELOCITY(z)->x = -CalcMaxWalkSpeed(z);
    } else {
      VELOCITY(z)->x = -CalcMaxWalkSpeed(z);
    }
  } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    SET_FACING_2(z, TRUE);
    if (ZERO_B4(z)->slip) {
      VELOCITY(z)->x += PIXEL(0.125);
      if (VELOCITY(z)->x > CalcMaxWalkSpeed(z)) VELOCITY(z)->x = CalcMaxWalkSpeed(z);
    } else {
      VELOCITY(z)->x = CalcMaxWalkSpeed(z);
    }
  }
}

static void Zero_WalkStep2(Player* z) {
  // 押している方を向いて歩く, 滑る床では少しずつ速くなる
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    SET_FACING_2(z, FALSE);
    if (ZERO_B4(z)->slip) {
      VELOCITY(z)->x -= PIXEL(0.125);
      if (VELOCITY(z)->x < -CalcDx(z)) VELOCITY(z)->x = -CalcDx(z);
    } else {
      VELOCITY(z)->x = -CalcDx(z);
    }
  } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    SET_FACING_2(z, TRUE);
    if (ZERO_B4(z)->slip) {
      VELOCITY(z)->x += PIXEL(0.125);
      if (VELOCITY(z)->x > CalcDx(z)) VELOCITY(z)->x = CalcDx(z);
    } else {
      VELOCITY(z)->x = CalcDx(z);
    }
  }

  // 足が着くコマで足音を鳴らす
  if (((z->motion.cmdIdx == 3) || (z->motion.cmdIdx == 8)) && (z->motion.duration < 2)) {
    PlaySound(SE_WALK);
  }
}

static void Zero_DashStep0(Player*);
static void Zero_DashStep1(Player*);

static void Zero_Dash(Player* z) {
  static const PlayerFunc sDashSteps[] = {
      [DASH_STEP_0] = Zero_DashStep0,
      [DASH_STEP_1] = Zero_DashStep1,
  };
  sDashSteps[z->mode[3]](z);
}

// 0x0802A6A0
// ダッシュを始める, シャドウダッシュのチップを付けていれば残像の色を変えて無敵の体にする
static void Zero_DashStep0(Player* z) {
  if (ZERO_B4(z)->input.pad & PAD_DASH_NEW) {
    ZERO_B4(z)->dashTimer = 28;
    ZERO_B4(z)->dashDustTimer = 0;
    SetSpriteAnimation(z, MOTION(CM003_ZERO_DASH, 0));
    CreatePlayerVFX(&z->pos, PLAYER_VFX_DASH_START, (z->flags & X_FLIP) != 0);

    if (ZERO_B4(z)->shadow == NULL) {
      ZERO_B4(z)->shadow = CreateAfterImages((Entity*)z);
    }

    if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && ((ZERO_B4(z)->status.foot == FOOT_CHIP_SHADOW) || (ZERO_B4(z)->status.foot == FOOT_CHIP_ULTIMA))) {
      Player_LoadShadowDashPalette(z, GetZeroColor(z));
      ZERO_B4(z)->bodyShape = BODY_SHAPE_SHADOW;
    }

    PlaySound(SE_DASH_1);
  }

  z->mode[3] = DASH_STEP_1;
  Zero_DashStep1(z);
}

// 0x0802A74C
// ダッシュ中, 土煙を出しながら押している方へ進み, 時間が切れたら歩きか立ちに戻る
static void Zero_DashStep1(Player* z) {
  if (ZERO_B4(z)->bodyShape != BODY_SHAPE_SHADOW) ZERO_B4(z)->bodyShape = BODY_SHAPE_DASH;

  ZERO_B4(z)->dashDustTimer++;
  if (ZERO_B4(z)->dashDustTimer == 3) {
    ZERO_B4(z)->dashDustTimer = 0;
    CreateDashDust(&z->pos, (z->flags & X_FLIP) != 0);
  }

  if (!ZERO_B4(z)->cannotMove) {
    bool8 xflip;
    if (ZERO_B4(z)->input.pad & PAD_LEFT) {
      xflip = FALSE;
    } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
      xflip = TRUE;
    } else {
      xflip = (z->flags & X_FLIP) != 0;
    }
    SET_FACING_2(z, xflip);

    // 滑る床では少しずつ速くなる
    if (ZERO_B4(z)->slip) {
      if (xflip) {
        VELOCITY(z)->x += PIXEL(0.125);
        if (VELOCITY(z)->x > GetDashSpeed(z)) VELOCITY(z)->x = GetDashSpeed(z);
      } else {
        VELOCITY(z)->x -= PIXEL(0.125);
        if (VELOCITY(z)->x < -GetDashSpeed(z)) VELOCITY(z)->x = -GetDashSpeed(z);
      }
    } else {
      VELOCITY(z)->x = xflip ? GetDashSpeed(z) : -GetDashSpeed(z);
    }

    if (--ZERO_B4(z)->dashTimer == 0xFF) {
      if (ZERO_B4(z)->input.pad & (PAD_LEFT | PAD_RIGHT)) {
        z->mode[2] = GROUND_WALK, z->mode[3] = WALK_STEP_0;
      } else {
        z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
      }
    }
  }
}

static void Zero_StartJump(Player*);
static void Zero_JumpRise(Player*);
static void Zero_JumpFall(Player*);

void Zero_UpdateAir(Player* z) {
  static const PlayerFunc sAirUpdates[] = {
      [AIR_JUMP] = Zero_StartJump,
      [AIR_RISE] = Zero_JumpRise,
      [AIR_FALL] = Zero_JumpFall,
  };
  sAirUpdates[z->mode[2]](z);
}

// 0x0802A8B8
// ジャンプの種類ごとに踏み切りの速さとモーションを決め, 上昇に移る
static void Zero_StartJump(Player* z) {
  switch (z->mode[3]) {  // ZeroJumpKind
    case NORMAL_JUMP: {
      SetSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3));
      VELOCITY(z)->y = -Zero_GetJumpPower(z);
      if (abs(VELOCITY(z)->x) < CalcDx(z)) {
        VELOCITY(z)->x = CalcDx(z);
      }
      ZERO_B4(z)->dashJumpGrace = 4;
      break;
    }

    case DOUBLE_JUMP: {
      SetSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 0));
      VELOCITY(z)->y = -Zero_GetDoubleJumpPower(z);
      if (ZERO_B4(z)->blownSpeed != 0) {
        ZERO_B4(z)->blownSpeed = 0;
        VELOCITY(z)->x = CalcDx(z);
      }
      if (abs(VELOCITY(z)->x) < CalcDx(z)) {
        VELOCITY(z)->x = CalcDx(z);
      }
      break;
    }

    case WALL_JUMP: {
      CreateWallKickDust(&z->pos, (z->flags & X_FLIP) != 0);
      // ダッシュを押していれば壁から離れる向きへダッシュジャンプする, 壁と反対へ押していれば壁から 16 ピクセル離す
      if (ZERO_B4(z)->input.pad & PAD_DASH) {
        SetSpriteAnimation(z, MOTION(CM006_ZERO_WALL_AIR, 1));
        if (z->flags & X_FLIP) {
          if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
            z->pos.x += PIXEL(16);
            z->pos.x += (Collision_PushOutLeftTilesOnly(z->pos.x, z->pos.y) - PIXEL(7));
          }
          SET_FACING_2(z, FALSE);
          VELOCITY(z)->x = -GetDashSpeed(z);
        } else {
          if (ZERO_B4(z)->input.pad & PAD_LEFT) {
            z->pos.x -= PIXEL(16);
            z->pos.x += (Collision_PushOutRightTilesOnly(z->pos.x, z->pos.y) + PIXEL(7));
          }
          SET_FACING_2(z, TRUE);
          VELOCITY(z)->x = GetDashSpeed(z);
        }
        if (ZERO_B4(z)->shadow == NULL) {
          ZERO_B4(z)->shadow = CreateAfterImages((Entity*)z);
        }
      } else {
        SetSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 1));
        VELOCITY(z)->x = (z->flags & X_FLIP) ? -CalcDx(z) : CalcDx(z);
      }
      ZERO_B4(z)->wallJumpLock = 7;
      VELOCITY(z)->y = -Zero_GetWallJumpPower(z);
      ZERO_B4(z)->blownSpeed = 0;
      PlaySound(SE_WALLJUMP);
      break;
    }

    case ROD_JUMP: {
      VELOCITY(z)->y = -GetRodJumpPower(z);
      VELOCITY(z)->x = ZERO_B4(z)->recoilJumpDx;
      if (abs(VELOCITY(z)->x) < CalcDx(z)) {
        VELOCITY(z)->x = CalcDx(z);
      }
      if ((abs(VELOCITY(z)->x) >= GetDashSpeed(z)) && (ZERO_B4(z)->shadow == NULL)) {
        ZERO_B4(z)->shadow = CreateAfterImages((Entity*)z);
      }
      ZERO_B4(z)->dashJumpGrace = 4;
      break;
    }

    case SPLIT_HEAVENS_JUMP: {
      ZERO_B4(z)->splitHeavensWait = 0;
      VELOCITY(z)->y = (ZERO_B4(z)->status.element == ELEMENT_FLAME) ? -Zero_GetFlameSplitHeavensPower(z) : -Zero_GetSplitHeavensPower(z);
      if (z->flags & X_FLIP) {
        VELOCITY(z)->x = GetSplitHeavenSpeed(z);
      } else {
        VELOCITY(z)->x = -GetSplitHeavenSpeed(z);
      }
      break;
    }
  }
  z->mode[2] = AIR_RISE;
  Zero_JumpRise(z);
}

static void Zero_NormalJumpRise(Player*);
static void Zero_DoubleJumpRise(Player*);
static void Zero_WallJumpRise(Player*);
static void Zero_RodJumpRise(Player*);
static void Zero_SplitHeavensJumpRise(Player*);

static void Zero_JumpRise(Player* z) {
  static const PlayerFunc sJumpRises[] = {
      [NORMAL_JUMP] = Zero_NormalJumpRise,
      [DOUBLE_JUMP] = Zero_DoubleJumpRise,
      [WALL_JUMP] = Zero_WallJumpRise,
      [ROD_JUMP] = Zero_RodJumpRise,
      [SPLIT_HEAVENS_JUMP] = Zero_SplitHeavensJumpRise,
  };

  if ((((gWorld.map.id & 0x7F) == ST_TWILIGHT_DESERT) && TwilightDesert_IsSandShifting()) || (ZERO_B4(z)->quicksandTimer != 0)) {
    Player_PushOutOfQuicksand(z, gZeroTerrainBoxes);
  }
  sJumpRises[z->mode[3]](z);
}

// 普通のジャンプで上がっている間, 空中ダッシュと左右の移動を受け付け, 頭をぶつけるか下に向かい始めたら落下に移る
static void Zero_NormalJumpRise(Player* z) {
  Zero_b4* b4;
  TileAttr attr;
  s16 dx;
  MotionID m = MOTION_VALUE(z);
  if ((m != MOTION(CM004_ZERO_AIR, 3)) && (IsSpriteAnimEnd(z))) {
    GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 3), 1, 4);
  }

  // 踏み切ってすぐの間だけダッシュを受け付ける
  if (ZERO_B4(z)->dashJumpGrace > 0) {
    ZERO_B4(z)->dashJumpGrace--;
    if (ZERO_B4(z)->input.pad & PAD_DASH_NEW) {
      PlaySound(SE_DASH_1);
      ZERO_B4(z)->dashJumpGrace = 0;
      VELOCITY(z)->x = GetDashSpeed(z);
      if (ZERO_B4(z)->shadow == NULL) {
        ZERO_B4(z)->shadow = CreateAfterImages((Entity*)z);
      }
    }
  }

  // 吹き飛ばされているときはその速さで, そうでなければ押している方へ進んで向きを変える
  if (ZERO_B4(z)->blownSpeed != 0) {
    dx = ZERO_B4(z)->blownSpeed;
  } else if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    dx = -abs(VELOCITY(z)->x);
    SET_FACING_2(z, FALSE);
  } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    dx = abs(VELOCITY(z)->x);
    SET_FACING_2(z, TRUE);
  } else {
    dx = 0;
  }
  b4 = ZERO_B4(z);
  z->pos.x += dx;
  if (Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) != 0) b4->blownSpeed = 0;
  if (Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) b4->blownSpeed = 0;

  z->pos.y += VELOCITY(z)->y;
  VELOCITY(z)->y += Zero_GetFallAcceleration(z);

  // 頭をぶつけるか下に向かい始めたら落下に移る
  attr = Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (attr == 0) {
    attr = Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  }
  if ((VELOCITY(z)->y > 0) || (attr != 0)) {
    z->mode[2] = AIR_FALL;
    z->mode[3] = JUMP_FALL_STEP_0;
  }
}

// 2 段ジャンプで上がっている間, 左右の移動を受け付け, 頭をぶつけるか下に向かい始めたら落下に移る
static void Zero_DoubleJumpRise(Player* z) {
  s16 dx;
  TileAttr attr;
  MotionID m = MOTION_VALUE(z);
  if ((m != MOTION(CM004_ZERO_AIR, 0)) && (IsSpriteAnimEnd(z))) {
    GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 0), 1, 4);
  }

  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    dx = -abs(VELOCITY(z)->x);
    SET_FACING_2(z, FALSE);
  } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    dx = abs(VELOCITY(z)->x);
    SET_FACING_2(z, TRUE);
  } else {
    dx = 0;
  }
  z->pos.x += dx;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);

  z->pos.y += VELOCITY(z)->y;
  VELOCITY(z)->y += Zero_GetFallAcceleration(z);

  attr = Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (attr == 0) {
    attr = Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  }
  if ((VELOCITY(z)->y > 0) || (attr != 0)) {
    z->mode[2] = AIR_FALL;
    z->mode[3] = JUMP_FALL_STEP_0;
  }
}

// 0x0802AEB0
// 壁を蹴って上がっている間, 蹴った直後は操作を受け付けず, その後は左右の移動を受け付ける
static void Zero_WallJumpRise(Player* z) {
  s16 dx;
  Zero_b4* b4;
  TileAttr attr;

  // 蹴った最初のコマでダッシュを押していたら, 壁から離れる向きへのダッシュジャンプにする
  MotionID m = MOTION_VALUE(z);
  if ((m == MOTION(CM005_ZERO_WALL, 1)) && (z->motion.cmdIdx == 0) && (ZERO_B4(z)->input.pad & PAD_DASH)) {
    GotoSpriteAnimation(z, MOTION(CM006_ZERO_WALL_AIR, 1), 1, 4);
    if (z->flags & X_FLIP) {
      SET_FACING_2(z, FALSE);
      VELOCITY(z)->x = -GetDashSpeed(z);
    } else {
      SET_FACING_2(z, TRUE);
      VELOCITY(z)->x = GetDashSpeed(z);
    }
    if (ZERO_B4(z)->shadow == NULL) {
      ZERO_B4(z)->shadow = CreateAfterImages((Entity*)z);
    }
  }

  if (ZERO_B4(z)->wallJumpLock != 0) {
    ZERO_B4(z)->wallJumpLock--;
    dx = VELOCITY(z)->x;
  } else {
    u8 xflip = (z->flags & X_FLIP) != 0;

    if (ZERO_B4(z)->input.pad & PAD_LEFT) {
      dx = -abs(VELOCITY(z)->x);
      SET_FACING_2(z, FALSE);
    } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
      dx = abs(VELOCITY(z)->x);
      SET_FACING_2(z, TRUE);
    } else {
      dx = 0;
    }

    // 向きか速さを変えたら普通のジャンプにする
    if (ZERO_B4(z)->shadow == NULL) {
      if (xflip != ((z->flags & X_FLIP) != 0)) {
        SetSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 2));
        z->mode[3] = NORMAL_JUMP;
      }
    } else {
      if (dx != VELOCITY(z)->x) {
        SetSpriteAnimation(z, MOTION(CM006_ZERO_WALL_AIR, 2));
        z->mode[3] = NORMAL_JUMP;
      }
    }
  }

  b4 = ZERO_B4(z);
  z->pos.x += dx;
  if (Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) != 0) b4->blownSpeed = 0;
  if (Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) b4->blownSpeed = 0;

  z->pos.y += VELOCITY(z)->y;
  VELOCITY(z)->y += Zero_GetFallAcceleration(z);

  attr = Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (attr == 0) attr = Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  if ((VELOCITY(z)->y > 0) || (attr != 0)) {
    z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
  }
}

// リコイルロッドで跳ね上がっている間, 左右の移動を受け付け, 頭をぶつけるか下に向かい始めたら落下に移る
static void Zero_RodJumpRise(Player* z) {
  s16 dx;
  TileAttr attr;

  // 吹き飛ばされているときはその速さで, そうでなければ押している方へ進んで向きを変える
  if (ZERO_B4(z)->blownSpeed != 0) {
    dx = ZERO_B4(z)->blownSpeed;
  } else if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    dx = -abs(VELOCITY(z)->x);
    SET_FACING_2(z, FALSE);
  } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    dx = abs(VELOCITY(z)->x);
    SET_FACING_2(z, TRUE);
  } else {
    dx = 0;
  }
  z->pos.x += dx;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);

  z->pos.y += VELOCITY(z)->y;
  VELOCITY(z)->y += Zero_GetFallAcceleration(z);

  attr = Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if ((VELOCITY(z)->y > 0) || (attr != 0)) {
    z->mode[2] = AIR_FALL;
    z->mode[3] = JUMP_FALL_STEP_0;
  }
}

// 龍炎刃で上がっている間, 8 フレーム経ってからセイバーのボタンを離すか, 頭をぶつけるか, 下に向かい始めたら落下に移る
static void Zero_SplitHeavensJumpRise(Player* z) {
  bool8 released;
  TileAttr attr;
  Zero_b4* b4 = ZERO_B4(z);

  z->pos.x += VELOCITY(z)->x;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  z->pos.y += VELOCITY(z)->y;
  VELOCITY(z)->y += Zero_GetFallAcceleration(z);

  released = FALSE;
  if (ZERO_B4(z)->splitHeavensWait < 8) {
    ZERO_B4(z)->splitHeavensWait++;
  } else {
    if ((b4->status).weapons[0] == WEAPON_SABER) {
      if (!(ZERO_B4(z)->input.pad & PAD_MAIN)) released = TRUE;
    } else {
      if (!(ZERO_B4(z)->input.pad & PAD_SUB)) released = TRUE;
    }
  }

  attr = Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if ((VELOCITY(z)->y > 0) || (attr != 0) || released) {
    z->mode[2] = AIR_FALL;
    z->mode[3] = JUMP_FALL_STEP_0;
    VELOCITY(z)->x = CalcDx(z);
  }
}

static void Zero_JumpFallStep0(Player*);
static void Zero_JumpFallStep1(Player*);
static void Zero_JumpFallStep2(Player*);

static void Zero_JumpFall(Player* z) {
  static const PlayerFunc sJumpFallSteps[] = {
      [JUMP_FALL_STEP_0] = Zero_JumpFallStep0,
      [JUMP_FALL_STEP_1] = Zero_JumpFallStep1,
      [JUMP_FALL_STEP_2] = Zero_JumpFallStep2,
  };

  if ((((gWorld.map.id & 0x7F) == ST_TWILIGHT_DESERT) && TwilightDesert_IsSandShifting()) || (ZERO_B4(z)->quicksandTimer != 0)) {
    Player_PushOutOfQuicksand(z, gZeroTerrainBoxes);
  }
  sJumpFallSteps[z->mode[3]](z);
}

// 0x0802B30C
// 落ち始め, 空中ジャンプをしていなければ落下のモーションにし, 横に止まっていれば歩きの速さを持たせる
static void Zero_JumpFallStep0(Player* z) {
  s32 dx;

  if (!ZERO_B4(z)->airJumped) {
    MotionID m = MOTION_VALUE(z);
    if (m != MOTION(CM004_ZERO_AIR, 4)) {
      SetSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4));
    }
  } else {
    SetSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 1));
  }

  dx = VELOCITY(z)->x;
  if ((dx == 0) && (dx < CalcDx(z))) {
    VELOCITY(z)->x = CalcDx(z);
  }

  VELOCITY(z)->y = 0;
  z->mode[3] = JUMP_FALL_STEP_1;
  Zero_JumpFallStep1(z);
}

// 落ちている間, 左右の移動を受け付け, 着地したら地上に戻る
static void Zero_JumpFallStep1(Player* z) {
  s16 dx;

  // 吹き飛ばされているときはその速さで, そうでなければ押している方へ進んで向きを変える
  if (ZERO_B4(z)->blownSpeed != 0) {
    dx = ZERO_B4(z)->blownSpeed;
  } else if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    dx = -abs(VELOCITY(z)->x);
    SET_FACING_2(z, FALSE);
  } else if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    dx = abs(VELOCITY(z)->x);
    SET_FACING_2(z, TRUE);
  } else {
    dx = 0;
  }
  z->pos.x += dx;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);

  z->pos.y += VELOCITY(z)->y;
  Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);

  // すり抜け中でなく, 床に着いたら地上に戻る
  if (!ZERO_B4(z)->softPlatform && (Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) && (Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) != 0)) {
    z->mode[1] = ZERO_GROUND;
    z->mode[2] = GROUND_IDLE;
    z->mode[3] = IDLE_STEP_0;
    VELOCITY(z)->x = dx;
    PlaySound(SE_WALK);
    return;
  }

  VELOCITY(z)->y += Zero_GetFallAcceleration(z);
  if (VELOCITY(z)->y > Zero_GetMaxFallSpeed(z)) VELOCITY(z)->y = Zero_GetMaxFallSpeed(z);
}

// 着地処理 or 落下速度の更新
// 左右には動かずに落ち, 着地したら地上に戻って攻撃の状態を片付ける
static void Zero_JumpFallStep2(Player* z) {
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  z->pos.y += VELOCITY(z)->y;
  Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);

  // すり抜け中でなく, 床に着いたら地上に戻る
  if (!ZERO_B4(z)->softPlatform && (Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) && (Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) != 0)) {
    z->mode[1] = ZERO_GROUND;
    z->mode[2] = GROUND_IDLE;
    z->mode[3] = IDLE_STEP_0;
    ZERO_B4(z)->attackState8[1] = IDLE_SABER_SMASH;
    ZERO_B4(z)->attackState8[2] = 0;
    VELOCITY(z)->x = 0;
    ZERO_B4(z)->cannotShield = FALSE;
    PlaySound(SE_WALK);
    return;
  }

  VELOCITY(z)->y += Zero_GetFallAcceleration(z);
  if (VELOCITY(z)->y > Zero_GetMaxFallSpeed(z)) VELOCITY(z)->y = Zero_GetMaxFallSpeed(z);
}

static void Zero_StartWallSlide(Player*);
static void Zero_WallSlide(Player*);

void Zero_UpdateWall(Player* z) {
  static const PlayerFunc sWallUpdates[] = {
      [WALL_START] = Zero_StartWallSlide,
      [WALL_SLIDE] = Zero_WallSlide,
  };
  ZERO_B4(z)->airJumped = FALSE;
  sWallUpdates[z->mode[2]](z);
}

// 壁に張り付く, 残像を消して止まり, 壁ずりに移る
static void Zero_StartWallSlide(Player* z) {
  SetSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0));
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }
  VELOCITY(z)->x = 0;
  VELOCITY(z)->y = 0;
  ZERO_B4(z)->wallDustTimer = 8;
  z->mode[2] = WALL_SLIDE;
  Zero_WallSlide(z);
}

// 0x0802B608
// 壁ずり、壁ジャンプ関連
// 壁ずり中, 押している方へ 1 ピクセル寄せて壁から押し出し, ずり落ちながら土煙を出し, 着地したら地上に戻る
static void Zero_WallSlide(Player* z) {
  TileAttr attr;
  ZERO_B4(z)->bodyShape = BODY_SHAPE_WALL;

  // トゲに触れたら即死
  attr = Player_GetAttrAtCenter(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (attr & TATTR_SPIKE) {
    InstantlyKilling(z);
    Zero_UpdateDamaged(z);
    return;
  }

  if (ZERO_B4(z)->input.pad & PAD_RIGHT) z->pos.x += PIXEL(1);
  if (ZERO_B4(z)->input.pad & PAD_LEFT) z->pos.x -= PIXEL(1);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);

  VELOCITY(z)->y = Zero_GetWallSlideSpeed(z);
  z->pos.y += VELOCITY(z)->y;
  if (VELOCITY(z)->y != 0) {
    if (--ZERO_B4(z)->wallDustTimer == 0xFF) {
      ZERO_B4(z)->wallDustTimer = 4;
      CreateWallSlideDust(&z->pos, (z->flags & X_FLIP) != 0);
      PlaySound(SE_DASH_2);
    }
  } else {
    MotionID m;
    ZERO_B4(z)->wallDustTimer = 0;
    m = MOTION_VALUE(z);
    if ((m == MOTION(CM005_ZERO_WALL, 0)) && (z->motion.cmdIdx > 3)) {
      GotoSpriteAnimation(z, MOTION(CM005_ZERO_WALL, 0), 5, 2);
    }
  }

  // 床に着いたら地上に戻る
  if (Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) {
    attr = Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
    if (attr != 0) {
      z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
      PlaySound(SE_WALK);
    }
  }
}

static void Zero_LadderUp(Player*);
static void Zero_LadderDown(Player*);

void Zero_UpdateLadder(Player* z) {
  static const PlayerFunc sLadderUpdates[] = {
      [LADDER_UP] = Zero_LadderUp,
      [LADDER_DOWN] = Zero_LadderDown,
  };
  ZERO_B4(z)->airJumped = FALSE;
  (sLadderUpdates[z->mode[2]])(z);
}

static void Zero_LadderUpStep0(Player*);
static void Zero_LadderUpStep1(Player*);
static void Zero_LadderUpStep2(Player*);

static void Zero_LadderUp(Player* z) {
  // はしご登る処理シーケンス (0 -> 1 -> 2 -> 0 -> 1 -> 2 -> ...)
  static const PlayerFunc sLadderUpSteps[] = {
      [LADDER_UP_STEP_0] = Zero_LadderUpStep0,
      [LADDER_UP_STEP_1] = Zero_LadderUpStep1,
      [LADDER_UP_STEP_2] = Zero_LadderUpStep2,
  };
  (sLadderUpSteps[z->mode[3]])(z);
}

// はしごにつかまる, 残像を消してはしごのタイルの真ん中に寄せる
static void Zero_LadderUpStep0(Player* z) {
  if (ZERO_B4(z)->prevMode == ZERO_GROUND) {
    SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 0));
  } else {
    SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
  }

  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }
  z->pos.x = (z->pos.x & 0xFFFFF000) + PIXEL(8);
  VELOCITY(z)->x = 0;
  z->mode[3] = LADDER_UP_STEP_1;
  Zero_LadderUpStep1(z);
}

// はしごを登る, 上を押している間だけ登り, はしごの上端に着いたら登り切る
static void Zero_LadderUpStep1(Player* z) {
  MotionID m;

  if (IsElfUsed(z, ELF_MAYA)) {
    VELOCITY(z)->y = -PIXEL(2.5);
  } else {
    VELOCITY(z)->y = -PIXEL(2);
  }

  m = MOTION_VALUE(z);
  if (m == MOTION(CM007_ZERO_LADDER, 0)) {
    if (IsSpriteAnimEnd(z)) {
      SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1));
    }
  } else if (!ZERO_B4(z)->cannotMove) {
    if (ZERO_B4(z)->input.pad & PAD_UP_NEW) {
      GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 1), z->motion.cmdIdx, 1);
    }

    // 上を押していなければモーションを止める
    if (ZERO_B4(z)->input.pad & PAD_UP) {
      z->pos.y += VELOCITY(z)->y;
      if (Player_CheckCeilingOnLadder(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) {
        GotoSpriteAnimation(z, MOTION_VALUE(z), z->motion.cmdIdx, z->motion.duration + 1);
        z->pos.y -= VELOCITY(z)->y;
      } else if (Player_TryContinueLadderUp(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) == 3) {
        z->mode[3] = LADDER_UP_STEP_2;
        Zero_LadderUpStep2(z);
      } else if (((z->motion.cmdIdx == 2) || (z->motion.cmdIdx == 5)) && (z->motion.duration < 2)) {
        PlaySound(SE_LADDER);
      }
    } else {
      GotoSpriteAnimation(z, MOTION_VALUE(z), z->motion.cmdIdx, z->motion.duration + 1);
    }
  }
}

// はしごを登り切る, モーションが終わったら地上に戻る
static void Zero_LadderUpStep2(Player* z) {
  if (ZERO_B4(z)->cannotMove) {
    z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
    PlaySound(SE_WALK);
  } else {
    MotionID m = MOTION_VALUE(z);
    if (m != MOTION(CM007_ZERO_LADDER, 2)) {
      SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 2));
      z->pos.y = (z->pos.y & 0xFFFFF000) - 1;
    }
    if (IsSpriteAnimEnd(z)) {
      z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
    }
  }
}

static void Zero_LadderDownStep0(Player*);
static void Zero_LadderDownStep1(Player*);
static void Zero_LadderDownStep2(Player*);
static void Zero_LadderDownStep3(Player*);

static void Zero_LadderDown(Player* z) {
  // はしご降りる処理シーケンス (0 -> (1) -> 2 -> 3 -> 0 -> (1) -> 2 -> ...)
  static const PlayerFunc sLadderDownSteps[] = {
      [LADDER_DOWN_STEP_0] = Zero_LadderDownStep0,
      [LADDER_DOWN_STEP_1] = Zero_LadderDownStep1,
      [LADDER_DOWN_STEP_2] = Zero_LadderDownStep2,
      [LADDER_DOWN_STEP_3] = Zero_LadderDownStep3,
  };
  (sLadderDownSteps[z->mode[3]])(z);
}

// はしごにつかまって降り始める, 地上からなら足元のはしごへ降りるモーションを挟む
static void Zero_LadderDownStep0(Player* z) {
  if (ZERO_B4(z)->prevMode == ZERO_GROUND) {
    SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 3));
    z->mode[3] = LADDER_DOWN_STEP_1;
  } else {
    SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4));
    z->mode[3] = LADDER_DOWN_STEP_2;
  }

  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }
  z->pos.x = (z->pos.x & 0xFFFFF000) + PIXEL(8);
  VELOCITY(z)->x = 0;

  if (z->mode[3] == LADDER_DOWN_STEP_1) {
    Zero_LadderDownStep1(z);
  } else {
    Zero_LadderDownStep2(z);
  }
}

static void Zero_LadderDownStep1(Player* z) {
  MotionID m = MOTION_VALUE(z);
  if (m == MOTION(CM007_ZERO_LADDER, 3)) {
    if (!IsSpriteAnimEnd(z)) {
      return;
    }
    SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4));
  }
  z->pos.y += PIXEL(16);
  z->mode[3] = LADDER_DOWN_STEP_2;
}

// 0x0802BA74
// はしごを降りる, 下を押している間だけ降り, はしごが尽きたら落ちるか床に降りる
static void Zero_LadderDownStep2(Player* z) {
  if (IsElfUsed(z, ELF_MAYA)) {
    VELOCITY(z)->y = PIXEL(2.5);
  } else {
    VELOCITY(z)->y = PIXEL(2);
  }
  if (ZERO_B4(z)->cannotMove) return;

  if (ZERO_B4(z)->input.pad & PAD_DOWN_NEW) {
    GotoSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 4), z->motion.cmdIdx, 1);
  }

  // 下を押していなければモーションを止める
  if (ZERO_B4(z)->input.pad & PAD_DOWN) {
    u8 val;

    z->pos.y += VELOCITY(z)->y;
    val = Player_TryContinueLadderDown(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
    if (val == 0) {
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
    } else if (val == 3) {
      z->mode[3] = LADDER_DOWN_STEP_3;
      Zero_LadderDownStep3(z);
    } else if (((z->motion.cmdIdx == 1) || (z->motion.cmdIdx == 4)) && (z->motion.duration < 2)) {
      PlaySound(SE_LADDER);
    }
  } else {
    GotoSpriteAnimation(z, MOTION_VALUE(z), z->motion.cmdIdx, z->motion.duration + 1);
  }
}

// はしごを降り切る, 床の上に立たせ, モーションが終わったら地上に戻る
static void Zero_LadderDownStep3(Player* z) {
  if (!ZERO_B4(z)->cannotMove) {
    MotionID m = MOTION_VALUE(z);
    if (m != MOTION(CM007_ZERO_LADDER, 5)) {
      SetSpriteAnimation(z, MOTION(CM007_ZERO_LADDER, 5));
      z->pos.y = (z->pos.y & 0xFFFFF000) + 0xFFF;
      Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
    }
    if (IsSpriteAnimEnd(z)) {
      z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
    }
  }
}

static void Zero_StartDamaged(Player*);
static void Zero_Stun(Player*);
static void Zero_Killed(Player*);

void Zero_UpdateDamaged(Player* z) {
  static const PlayerFunc sDamagedUpdates[] = {
      [DAMAGED_START] = Zero_StartDamaged,
      [DAMAGED_STUN] = Zero_Stun,
      [DAMAGED_KILLED] = Zero_Killed,
  };
  (sDamagedUpdates[z->mode[2]])(z);
}

// 攻撃を受けた最初のフレーム, 残像と武器を片付け, 死んでいれば死亡へ, そうでなければのけぞりへ移る
static void Zero_StartDamaged(Player* z) {
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  ZERO_B4(z)->saberAction = 0xFF;
  ZERO_B4(z)->rodID = ROD_ID_NONE;
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_NONE;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
  if (((z->body).status & BODY_STATUS_DEAD) || ((z->body).hp == 0)) {
    z->mode[2] = DAMAGED_KILLED, z->mode[3] = DEATH_START;
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
    Zero_Killed(z);
    return;
  }

  z->mode[2] = DAMAGED_STUN, z->mode[3] = STUN_START;
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  Zero_Stun(z);
}

static void Zero_StartKnockBack(Player*);
static void Zero_AirKnockBack(Player*);

// のけぞっている間, モーションが終わったら空中なら落下へ, 地上なら立ちに戻る
static void Zero_Stun(Player* z) {
  static const PlayerFunc sStunSteps[] = {
      [STUN_START] = Zero_StartKnockBack,
      [STUN_KNOCKBACK] = Zero_KnockBack,
      [STUN_AIR_KNOCKBACK] = Zero_AirKnockBack,
  };
  (sStunSteps[z->mode[3]])(z);

  if (IsSpriteAnimEnd(z)) {
    if (z->mode[3] == STUN_AIR_KNOCKBACK) {
      GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
      z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_1;
      if (abs(VELOCITY(z)->x) < CalcDx(z)) {
        VELOCITY(z)->x = CalcDx(z);
      }
    } else {
      SetSpriteAnimation(z, Player_GetDefaultMotion(z));
      z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_1;
      VELOCITY(z)->x = 0;
    }
  }
}

static void Zero_Vanish(Player*);
static void Zero_Explode(Player*);
static void Zero_Dead(Player*);

// マグマなどの即死も含む
static void Zero_Killed(Player* z) {
  static const PlayerFunc sDeathSteps[] = {
      [DEATH_START] = Zero_StartDeath,
      [DEATH_VANISH] = Zero_Vanish,
      [DEATH_EXPLODE] = Zero_Explode,
      [DEATH_DEAD] = Zero_Dead,
  };
  (sDeathSteps[z->mode[3]])(z);
}

// のけぞりを始める, 吹き飛ばされていれば空中へ, アブソーバーやガンブルのときは押し戻しを弱める
static void Zero_StartKnockBack(Player* z) {
  bool8 xflip;

  z->mode[3] = STUN_KNOCKBACK;
  PlaySound(SE_ZERO_STUN);

  // 攻撃を受けた向きに合わせて, 前か後ろへのけぞる
  xflip = ((z->flags & X_FLIP) != 0);
  if (xflip != ZERO_B4(z)->attackedFromRight) {
    SetSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0));
  } else {
    SetSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0));
  }

  if ((ZERO_B4(z)->status.body == BODY_CHIP_ABSORBER) || IsElfUsed(z, ELF_GAMBUL)) {
    if (ZERO_B4(z)->blown) {
      ZERO_B4(z)->blown = FALSE;
      if (ZERO_B4(z)->attackedFromRight) {
        VELOCITY(z)->x = -PIXEL(1);
      } else {
        VELOCITY(z)->x = PIXEL(1);
      }
      VELOCITY(z)->y = 0;
    } else {
      VELOCITY(z)->x = 0;
      VELOCITY(z)->y = 0;
    }
  } else {
    if (ZERO_B4(z)->blown) {
      ZERO_B4(z)->blown = FALSE;
      if (ZERO_B4(z)->attackedFromRight) {
        VELOCITY(z)->x = -PIXEL(4);
      } else {
        VELOCITY(z)->x = PIXEL(4);
      }
      ZERO_B4(z)->blownSpeed = VELOCITY(z)->x;
      VELOCITY(z)->y = -PIXEL(4.25);
      z->mode[3] = STUN_AIR_KNOCKBACK;
      Zero_AirKnockBack(z);
      return;
    }

    // ライトボディは大きく押し戻される
    if (ZERO_B4(z)->status.body == BODY_CHIP_LIGHT) {
      if (ZERO_B4(z)->attackedFromRight) {
        VELOCITY(z)->x = -PIXEL(2);
      } else {
        VELOCITY(z)->x = PIXEL(2);
      }
    } else {
      if (ZERO_B4(z)->attackedFromRight) {
        VELOCITY(z)->x = -PIXEL(1);
      } else {
        VELOCITY(z)->x = PIXEL(1);
      }
    }
    VELOCITY(z)->y = 0;
  }

  if (ZERO_B4(z)->onGround) {
    z->mode[3] = STUN_KNOCKBACK;
    Zero_KnockBack(z);
  } else {
    z->mode[3] = STUN_AIR_KNOCKBACK;
    Zero_AirKnockBack(z);
  }
}

// 地上でのけぞっている間, 押し戻され, 足場がなくなったら空中ののけぞりに移る
void Zero_KnockBack(Player* z) {
  ZERO_B4(z)->blownSpeed = 0;
  VELOCITY(z)->y = 0;
  ZERO_B4(z)->onGround = TRUE;

  if ((((gWorld.map.id & 0x7F) == ST_TWILIGHT_DESERT) && TwilightDesert_IsSandShifting()) || (ZERO_B4(z)->quicksandTimer != 0)) {
    Player_PushOutOfQuicksand(z, gZeroTerrainBoxes);
  }

  z->pos.x += VELOCITY(z)->x;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) == 0) {
    z->mode[3] = STUN_AIR_KNOCKBACK;
  }
}

// 空中でのけぞっている間, 押し戻されながら落ち, 着地したら地上ののけぞりに移る
static void Zero_AirKnockBack(Player* z) {
  if ((((gWorld.map.id & 0x7F) == ST_TWILIGHT_DESERT) && TwilightDesert_IsSandShifting()) || (ZERO_B4(z)->quicksandTimer != 0)) {
    Player_PushOutOfQuicksand(z, gZeroTerrainBoxes);
  }

  z->pos.x += VELOCITY(z)->x;
  if (Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) != 0) ZERO_B4(z)->blownSpeed = 0;
  if (Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) ZERO_B4(z)->blownSpeed = 0;
  z->pos.y += VELOCITY(z)->y;
  Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);

  // すり抜け中でなく, 床に着いたら地上ののけぞりに移る
  if (!ZERO_B4(z)->softPlatform && (Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) != 0) && (Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) != 0)) {
    z->mode[3] = STUN_KNOCKBACK;
    return;
  }

  VELOCITY(z)->y += Zero_GetFallAcceleration(z);
  if (VELOCITY(z)->y > Zero_GetMaxFallSpeed(z)) VELOCITY(z)->y = Zero_GetMaxFallSpeed(z);
}

// 死んだ最初のフレーム, ミッションの状態をゼロの死亡にし, 当たり判定を外してのけぞる
void Zero_StartDeath(Player* z) {
  bool8 xflip;

  gStageRun.missionStatus &= ~MISSION_STAY;
  gStageRun.missionStatus |= MISSION_PLAYER_DEAD;
  EXIT_BODY(z);
  PlaySound(SE_ZERO_STUN);

  xflip = ((z->flags & X_FLIP) != 0);
  if (xflip != ZERO_B4(z)->attackedFromRight) {
    SetSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0));
  } else {
    SetSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0));
  }

  z->mode[3] = DEATH_VANISH;
  Zero_Vanish(z);
}

// のけぞりのモーションが進んだら姿を消し, ティウンティウンのグラフィックを読む
static void Zero_Vanish(Player* z) {
  if (z->motion.cmdIdx != 0) {
    z->flags &= ~DISPLAY;
    ZERO_B4(z)->animDisabled = TRUE;
    REQUEST_OBJECT_GRAPHIC(OM235_TIUN_TIUN);
    z->mode[3] = DEATH_EXPLODE;
  }
}

// ティウンティウン
static void Zero_Explode(Player* z) {
  ZERO_B4(z)->animDisabled = TRUE;
  PlaySound(SE_ZERO_DEATH);
  CreateTiunTiun(z->pos.x, z->pos.y - PIXEL(16), TRUE);
  z->mode[3] = DEATH_DEAD;
}

static void Zero_Dead(Player* z) { ZERO_B4(z)->animDisabled = TRUE; }

static void Zero_StartDoor2D(Player*);
static void Zero_WaitDoor2D(Player*);

void Zero_UpdateDoor2D(Player* z) {
  static const PlayerFunc sDoor2DUpdates[] = {
      [DOOR_2D_START] = Zero_StartDoor2D,
      [DOOR_2D_WAIT] = Zero_WaitDoor2D,
  };
  ZERO_B4(z)->bodyShape = BODY_SHAPE_DOOR_2D;
  (sDoor2DUpdates[z->mode[2]])(z);
}

// 0x0802C168
// 扉を通り始める, 残像と武器を片付けて止まり, エリアの切り替えを待つ
static void Zero_StartDoor2D(Player* z) {
  if (ZERO_B4(z)->prevMode == ZERO_GROUND) {
    SetSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0));
  } else {
    GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 2, 1);
  }

  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  ZERO_B4(z)->saberAction = 0xFF;
  ZERO_B4(z)->rodID = ROD_ID_NONE;
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_NONE;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
  VELOCITY(z)->x = VELOCITY(z)->y = 0;
  z->mode[2] = DOOR_2D_WAIT;
  Zero_WaitDoor2D(z);
}

// 0x0802C1F4
// エリアの切り替えが終わったら, 地上から入ったなら地上に, 空中から入ったなら落下に戻る
static void Zero_WaitDoor2D(Player* z) {
  MotionID m;
  if (ZERO_B4(z)->isAreaChange) return;

  m = MOTION_VALUE(z);
  if (m == MOTION(CM002_ZERO_RUN, 0)) {
    z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
    VELOCITY(z)->x = 0;
  } else {
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
  }
}

static void Zero_StartDoor3D(Player*);
static void Zero_WalkToDoor3D(Player*);
static void Zero_InDoor3D(Player*);

void Zero_UpdateDoor3D(Player* z) {
  static const PlayerFunc sDoor3DUpdates[] = {
      [DOOR_3D_START] = Zero_StartDoor3D,
      [DOOR_3D_WALK_TO] = Zero_WalkToDoor3D,
      [DOOR_3D_INSIDE] = Zero_InDoor3D,
  };  // 0x0835E530
  ZERO_B4(z)->bodyShape = BODY_SHAPE_DOOR_3D;
  (sDoor3DUpdates[z->mode[2]])(z);
}

// 奥のドアに入り始める, 残像と武器を片付けてドアの処理に任せる
static void Zero_StartDoor3D(Player* z) {
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  KillAllWeapons(ZSaber_Delete);
  ZERO_B4(z)->door3d_x = 0;
  gIsUsingDoor3D = TRUE;
  z->mode[2] = DOOR_3D_INSIDE, z->mode[3] = 0;
  Zero_InDoor3D(z);
}

// 0x0802C2A4, 使われてないかも？
static void Zero_WalkToDoor3D(Player* z) {
  bool32 ok = FALSE;
  if (z->mode[3] == 0) {
    SetSpriteAnimation(z, MOTION(CM002_ZERO_RUN, 0));
    if (z->pos.x > ZERO_B4(z)->door3d_x) {
      SET_FACING_2(z, FALSE);
      VELOCITY(z)->x = -PIXEL(2);
    } else {
      SET_FACING_2(z, TRUE);
      VELOCITY(z)->x = PIXEL(2);
    }
    z->mode[3]++;
  } else {
    z->pos.x += VELOCITY(z)->x;
    if (z->flags & X_FLIP) {
      if (z->pos.x > ZERO_B4(z)->door3d_x) {
        z->pos.x = ZERO_B4(z)->door3d_x;
        ok = TRUE;
      }
    } else {
      if (z->pos.x < ZERO_B4(z)->door3d_x) {
        z->pos.x = ZERO_B4(z)->door3d_x;
        ok = TRUE;
      }
    }
  }
  if (ok) {
    SetSpriteAnimation(z, MOTION(CM054_ZERO_DOOR_3D, 0));
    z->mode[2] = DOOR_3D_INSIDE, z->mode[3] = 0;
  }
}

// 奥のドアに入っている間, ドアの処理が終わったら床に立たせて地上に戻る
static void Zero_InDoor3D(Player* z) {
  if (z->mode[3] == 0) {
    SetSpriteAnimation(z, MOTION(CM054_ZERO_DOOR_3D, 0));
    z->mode[3]++;
  }
  if (!gIsUsingDoor3D) {
    z->pos.y = Collision_FindFloorYTilesOnly(z->pos.x, z->pos.y);
    z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
    VELOCITY(z)->x = 0;
  }
}

static void Zero_StartBinded(Player*);
static void Zero_BindedOnGround(Player*);
static void Zero_BindedInAir(Player*);

void Zero_UpdateBinded(Player* z) {
  static const PlayerFunc sBindedUpdates[] = {
      [BINDED_START] = Zero_StartBinded,
      [BINDED_ON_GROUND] = Zero_BindedOnGround,
      [BINDED_IN_AIR] = Zero_BindedInAir,
  };
  (sBindedUpdates[z->mode[2]])(z);
}

// 拘束された最初のフレーム, のけぞるモーションにして残像と武器を片付け, 足場があるかで地上か空中の拘束に移る
static void Zero_StartBinded(Player* z) {
  TileAttr attr;

  if (ZERO_B4(z)->struggleRequest != 0) {
    if (ZERO_B4(z)->struggleMotion == 0) {
      GotoSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0), 3, 4);
    } else {
      GotoSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0), 3, 4);
    }
    ZERO_B4(z)->struggleRequest = 0;
  } else {
    bool8 xflip = (z->flags & X_FLIP) != 0;
    if (xflip != ZERO_B4(z)->attackedFromRight) {
      GotoSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0), 3, 4);
    } else {
      GotoSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0), 3, 4);
    }
  }

  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }
  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  ZERO_B4(z)->saberAction = 0xFF;
  ZERO_B4(z)->rodID = ROD_ID_NONE;
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_NONE;
  ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
  VELOCITY(z)->x = VELOCITY(z)->y = 0;

  attr = Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (attr == 0) {
    z->mode[2] = BINDED_IN_AIR, z->mode[3] = 0;
    Zero_BindedInAir(z);
  } else {
    z->mode[2] = BINDED_ON_GROUND, z->mode[3] = 0;
    Zero_BindedOnGround(z);
  }
}

// 地上で拘束されている間, ボタンの連打で拘束を弱め, 振りほどくか拘束が解けたら地上に戻る
static void Zero_BindedOnGround(Player* z) {
  u32 mash;
  MotionID m;

  ZERO_B4(z)->onGround = TRUE;

  // ボタンを連打した分だけ拘束を弱め, もがくモーションを交互に出す
  mash = Zero_IsButtonMashed(z);
  if (mash) {
    if ((z->body).bindStrength < mash) {
      (z->body).bindStrength = 0;
    } else {
      (z->body).bindStrength -= mash;
    }
    m = MOTION_VALUE(z);
    if (m == MOTION(CM050_ZERO_STUN, 0)) {
      GotoSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0), 3, 4);
    } else {
      GotoSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0), 3, 4);
    }
  }

  if (ZERO_B4(z)->struggleRequest != 0) {
    if (ZERO_B4(z)->struggleMotion == 0) {
      m = MOTION_VALUE(z);
      if (m != MOTION(CM050_ZERO_STUN, 0)) {
        GotoSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0), 3, 4);
      }
    } else {
      m = MOTION_VALUE(z);
      if (m != MOTION(CM049_ZERO_STUN, 0)) {
        GotoSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0), 3, 4);
      }
    }
    ZERO_B4(z)->struggleRequest = 0;
  }

  // 振りほどいたか, 拘束が解けたら地上に戻る
  if (((z->body).bindStrength == 0) || !((z->body).status & BODY_STATUS_BOUND)) {
    z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
    VELOCITY(z)->y = 0;
    Zero_UpdateGround(z);
    return;
  }

  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE) == 0) {
    z->mode[2] = BINDED_IN_AIR, z->mode[3] = 0;  // 足場がなければ空中の拘束へ
  }
}

// 空中で拘束されている間, ボタンの連打で拘束を弱め, 拘束されたまま落ちて着地したら地上の拘束に移る
static void Zero_BindedInAir(Player* z) {
  u32 mash;
  s32 x;
  MotionID m;

  // ボタンを連打した分だけ拘束を弱め, もがくモーションを交互に出す
  mash = Zero_IsButtonMashed(z);
  if (mash) {
    if ((z->body).bindStrength < mash) {
      (z->body).bindStrength = 0;
    } else {
      (z->body).bindStrength -= mash;
    }
    m = MOTION_VALUE(z);
    if (m == MOTION(CM050_ZERO_STUN, 0)) {
      GotoSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0), 3, 4);
    } else {
      GotoSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0), 3, 4);
    }
  }

  if (ZERO_B4(z)->struggleRequest != 0) {
    if (ZERO_B4(z)->struggleMotion == 0) {
      m = MOTION_VALUE(z);
      if (m != MOTION(CM050_ZERO_STUN, 0)) {
        GotoSpriteAnimation(z, MOTION(CM050_ZERO_STUN, 0), 3, 4);
      }
    } else {
      m = MOTION_VALUE(z);
      if (m != MOTION(CM049_ZERO_STUN, 0)) {
        GotoSpriteAnimation(z, MOTION(CM049_ZERO_STUN, 0), 3, 4);
      }
    }
    ZERO_B4(z)->struggleRequest = 0;
  }

  // 振りほどいたか, 拘束が解けたら落下に移る
  if (((z->body).bindStrength == 0) || !((z->body).status & BODY_STATUS_BOUND)) {
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
    VELOCITY(z)->y = 0;
    Zero_UpdateAir(z);
    return;
  }

  x = z->pos.x;
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  if (x != z->pos.x) {
    Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  }

  // 拘束されたまま落ちて, 着地したら地上の拘束へ
  z->pos.y += VELOCITY(z)->y;
  if (!ZERO_B4(z)->softPlatform && Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE) && Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE)) {
    z->mode[2] = BINDED_ON_GROUND, z->mode[3] = 0;
    return;
  }
  VELOCITY(z)->y += Zero_GetFallAcceleration(z);
  if (VELOCITY(z)->y > Zero_GetMaxFallSpeed(z)) {
    VELOCITY(z)->y = Zero_GetMaxFallSpeed(z);
  }
}

static void Zero_FloatStep0(Player*);
static void Zero_FloatStep1(Player*);
static void Zero_FloatStep2(Player*);

// バーエイド、バーリーフに助けられている状態
void Zero_UpdateFloat(Player* z) {
  static const PlayerFunc sFloatSteps[] = {
      [FLOAT_STEP_0] = Zero_FloatStep0,
      [FLOAT_STEP_1] = Zero_FloatStep1,
      [FLOAT_STEP_2] = Zero_FloatStep2,
  };

  // バーエイドかバーリーフを連れている間だけ浮かび, いなくなったら落ちる
  if ((ZERO_B4(z)->status.satelites[0] == ELF_BIRAID) || (ZERO_B4(z)->status.satelites[0] == ELF_BIRLEAF) || (ZERO_B4(z)->status.satelites[1] == ELF_BIRAID) || (ZERO_B4(z)->status.satelites[1] == ELF_BIRLEAF)) {
    (sFloatSteps[z->mode[2]])(z);
  } else {
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
    VELOCITY(z)->y = 0;
  }
  ZERO_B4(z)->blown = FALSE;
}

// 0x0802C81C
// 浮かび始める, 上へ打ち上げて残像を消す
static void Zero_FloatStep0(Player* z) {
  GotoSpriteAnimation(z, MOTION(CM004_ZERO_AIR, 4), 1, 3);
  ZERO_B4(z)->floatTimer = 60;
  VELOCITY(z)->y = -PIXEL(2);
  ZERO_B4(z)->blownSpeed = 0;
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }
  z->mode[2] = FLOAT_STEP_1;
  Zero_FloatStep1(z);
}

// 打ち上げられている間, 上に向かう速さがなくなったら浮かぶ
static void Zero_FloatStep1(Player* z) {
  z->pos.y += VELOCITY(z)->y;
  VELOCITY(z)->x = 0;
  VELOCITY(z)->y += PIXEL(0.063);
  Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  if (VELOCITY(z)->y > 0) {
    z->mode[2] = FLOAT_STEP_2;
    Zero_FloatStep2(z);
  }
}

// 0x0802C8AC
static void Zero_FloatStep2(Player* z) {
  s32 y = z->pos.y;

  // 十字キーで上下左右に動く, 床に触れたら上下の移動は取り消す
  if (ZERO_B4(z)->input.pad & PAD_RIGHT) {
    z->pos.x += PIXEL(1.5);
    SET_FACING_2(z, TRUE);
  }
  if (ZERO_B4(z)->input.pad & PAD_LEFT) {
    z->pos.x -= PIXEL(1.5);
    SET_FACING_2(z, FALSE);
  }
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfWall(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);

  if (ZERO_B4(z)->input.pad & PAD_UP) z->pos.y -= PIXEL(1.5);
  if (ZERO_B4(z)->input.pad & PAD_DOWN) z->pos.y += PIXEL(1.5);
  Player_PushOutOfCeiling(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], FALSE);
  Player_PushOutOfFloor(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE);
  if (Player_GetFloorAttr(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE)) {
    z->pos.y = y;
  }

  // 時間が切れるかジャンプを押したら落ちる
  if ((--ZERO_B4(z)->floatTimer == 0xFF) || (ZERO_B4(z)->input.pad & PAD_JUMP_NEW)) {
    z->mode[1] = ZERO_AIR, z->mode[2] = AIR_FALL, z->mode[3] = JUMP_FALL_STEP_0;
    VELOCITY(z)->y = 0;
  }
}

static void Zero_TalkStep0(Player*);
static void Zero_TalkStep1(Player*);

void Zero_UpdateTalk(Player* z) {
  static const PlayerFunc sTalkSteps[] = {
      [TALK_STEP_0] = Zero_TalkStep0,
      [TALK_STEP_1] = Zero_TalkStep1,
  };
  ZERO_B4(z)->bodyShape = BODY_SHAPE_DOOR_3D;
  (sTalkSteps[z->mode[2]])(z);
}

// 話し始める, 残像を消して会話が終わるのを待つ
static void Zero_TalkStep0(Player* z) {
  SetSpriteAnimation(z, MOTION(CM051_ZERO_STANCE, 0));

  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  gInChat = TRUE;
  z->mode[2] = TALK_STEP_1, z->mode[3] = 0;
  Zero_TalkStep1(z);
}

// 話している間, 話し相手の方を向き, 会話が終わったらモーションを終えて地上に戻る
static void Zero_TalkStep1(Player* z) {
  HitboxBody* body = gHitboxManager.talkTo;  // 話し相手

  // 話し相手の方を向く
  if ((body != NULL) && (body->owner != NULL)) {
    bool8 right;
    right = SET_SPRITE_XFLIP(z->spr, (body->owner)->pos.x > z->pos.x);
    if (right) {
      u8 flags = z->flags | X_FLIP;
      z->flags = flags;
    } else {
      z->flags &= ~X_FLIP;
    }
  }

  switch (z->mode[3]) {
    case 0: {
      if (!gInChat) {
        SetSpriteAnimation(z, MOTION(CM051_ZERO_STANCE, 1));
        z->mode[3]++;
      }
      break;
    }
    default: {
      if (IsSpriteAnimEnd(z)) {
        z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
        VELOCITY(z)->x = 0;
      }
      break;
    }
  }
}

static void Zero_TeleportStep0(Player*);
static void Zero_TeleportStep1(Player*);
static void Zero_TeleportStep2(Player*);
static void Zero_TeleportStep3(Player*);
static void Zero_TeleportStep4(Player*);

// 転送時の仁王立ち、転送直後のかがむ処理
void Zero_UpdateTeleport(Player* z) {
  static const PlayerFunc sTeleportSteps[] = {
      [TELEPORT_STEP_0] = Zero_TeleportStep0,
      [TELEPORT_STEP_1] = Zero_TeleportStep1,
      [TELEPORT_STEP_2] = Zero_TeleportStep2,
      [TELEPORT_STEP_3] = Zero_TeleportStep3,
      [TELEPORT_STEP_4] = Zero_TeleportStep4,
  };

  (sTeleportSteps[z->mode[2]])(z);
}

// 転送を始める, 残像を消し, 呼んだ側が mode[3] に入れておいた段階へ移る
static void Zero_TeleportStep0(Player* z) {
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  gInTransport = TRUE;
  z->mode[2] = z->mode[3];
  z->mode[3] = 0;
}

// 転送装置の真ん中へ駆け寄る
static void Zero_TeleportStep1(Player* p) {
  register Entity* r3 asm("r3");
  bool32 done = FALSE;
  if ((gHitboxManager.teleportal != NULL) && (r3 = ((gHitboxManager.teleportal)->owner), r3 != NULL)) {
    Entity* q = r3;
    if (p->mode[3] == 0) {
      if (p->pos.x != q->pos.x) {
        SetSpriteAnimation(p, MOTION(CM002_ZERO_RUN, 0));
        if (p->pos.x > q->pos.x) {
          SET_FACING_2(p, FALSE);
          VELOCITY(p)->x = -PIXEL(2);
        } else {
          SET_FACING_2(p, TRUE);
          VELOCITY(p)->x = PIXEL(2);
        }
        p->mode[3]++;
      } else {
        done = TRUE;
      }
    } else {
      p->pos.x += VELOCITY(p)->x;
      if (p->flags & X_FLIP) {
        register s32 qx asm("r0") = q->pos.x;
        if (p->pos.x > qx) {
          p->pos.x = qx;
          done = TRUE;
        }
      } else {
        s32 qx = r3->pos.x;
        if (p->pos.x < qx) {
          p->pos.x = qx;
          done = TRUE;
        }
      }
    }
  } else {
    done = TRUE;
  }
  if (done) p->mode[2] = TELEPORT_STEP_2, p->mode[3] = 0;
}

// 転送の前の構えのモーションを順に出す
static void Zero_TeleportStep2(Player* z) {
  MotionID m;
  switch (z->mode[3]) {
    case 0: {
      m = MOTION(CM051_ZERO_STANCE, 0);
      break;
    }
    case 1: {
      if (z->motion.state != ANIM_NEXT_GOTO) {
        return;
      }
      m = MOTION(CM052_ZERO_TELEPORT_START, 0);
      break;
    }
    case 2:
    default: {
      return;
    }
  }
  SetSpriteAnimation(z, m);
  z->mode[3]++;
}

// 転送されて姿を消し, 転送が終わるのを待つ
static void Zero_TeleportStep3(Player* z) {
  switch (z->mode[3]) {
    case 0: {
      SetSpriteAnimation(z, MOTION(CM052_ZERO_TELEPORT_START, 1));
      z->mode[3]++;
      break;
    }
    case 1: {
      if (IsSpriteAnimEnd(z)) {
        z->flags &= ~DISPLAY;
        z->mode[3]++;
      }
      break;
    }
    case 2: {
      if (!gInTransport) {
        z->mode[2] = TELEPORT_STEP_4, z->mode[3] = 0;
      }
      break;
    }
  }
}

// 転送先に現れ, 床に立たせてモーションが終わったら地上に戻る
static void Zero_TeleportStep4(Player* z) {
  switch (z->mode[3]) {
    case 0: {
      SetSpriteAnimation(z, MOTION(CM053_ZERO_TELEPORT_END, 2));
      z->pos.y = Collision_FindFloorYTilesOnly(z->pos.x, z->pos.y);
      Player_ResetSatelliteElfPosition(z);
      z->mode[3]++;
      break;
    }
    case 1: {
      z->flags |= DISPLAY;
      if (z->motion.state != ANIM_NEXT_GOTO) {
        return;
      }
      SetSpriteAnimation(z, MOTION(CM053_ZERO_TELEPORT_END, 1));
      z->mode[3]++;
      break;
    }
    case 2: {
      if (IsSpriteAnimEnd(z)) {
        z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
        VELOCITY(z)->x = 0;
      }
      break;
    }
    default: {
      break;
    }
  }
}

static void Zero_CyberDoorStep0(Player*);
static void Zero_CyberDoorStep1(Player*);
static void Zero_CyberDoorStep2(Player*);

void Zero_UpdateCyberDoor(Player* z) {
  static const PlayerFunc sCyberDoorSteps[] = {
      [CYBER_DOOR_STEP_0] = Zero_CyberDoorStep0,
      [CYBER_DOOR_STEP_1] = Zero_CyberDoorStep1,
      [CYBER_DOOR_STEP_2] = Zero_CyberDoorStep2,
  };

  ZERO_B4(z)->bodyShape = BODY_SHAPE_DOOR_2D;
  (sCyberDoorSteps[z->mode[2]])(z);
}

// サイバー空間のドアに入り始める, 残像を消して次の段階へ移る
static void Zero_CyberDoorStep0(Player* z) {
  if (ZERO_B4(z)->shadow != NULL) {
    ZERO_B4(z)->shadow->work[1] = 1;
    ZERO_B4(z)->shadow = NULL;
  }

  ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  z->mode[2]++;
  z->mode[3] = 0;
}

// 0x0802CD60
// ドアに入るモーションの後に姿を消し, 鳴らしている音を止める
static void Zero_CyberDoorStep1(Player* z) {
  switch (z->mode[3]) {
    case 0: {
      SetSpriteAnimation(z, MOTION(CM054_ZERO_DOOR_3D, 1));
      z->mode[3]++;
      break;
    }
    case 1: {
      if (IsSpriteAnimEnd(z)) {
        s16 n = ZERO_B4(z)->sound;
        if (n != MUS_NONE) {
          StopSound(n);
          ZERO_B4(z)->sound = MUS_NONE;
        }
        z->flags &= ~DISPLAY;
        z->mode[3]++;
      }
      break;
    }
    case 2: {
      break;
    }
    default: {
      break;
    }
  }
}

// 0x0802CDBC
// サイバー空間に出入りした後, 姿を現し, サイバー空間にいるときはエルフを出してから地上に戻る
static void Zero_CyberDoorStep2(Player* z) {
  switch (z->mode[3]) {
    case 0: {
      if (!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
        ZERO_B4(z)->inCyberSpace = FALSE;
        if (Player_GetMaxHP(z) < (z->body).hp) {
          (z->body).hp = Player_GetMaxHP(z);
        }
      }
      Player_ResetSatelliteElfPosition(z);
      KillAllWeapons((void*)ShieldFly_Delete);
      z->flags &= ~DISPLAY;
      z->work[2] = 20;
      z->mode[3]++;
      break;
    }
    case 1: {
      if (--z->work[2] == 0xFF) {
        z->mode[3]++;
      }
      break;
    }
    case 2: {
      z->flags |= DISPLAY;
      SetSpriteAnimation(z, MOTION(CM052_ZERO_TELEPORT_START, 2));
      z->pos.y = Collision_FindFloorYTilesOnly(z->pos.x, z->pos.y);
      z->mode[3]++;
      break;
    }
    case 3: {
      if (IsSpriteAnimEnd(z)) {
        z->work[2] = 0;
        if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
          if (Zero_QueryUnusedSatelliteElves(z, 0xFF)) {
            SetSpriteAnimation(z, MOTION(CM052_ZERO_TELEPORT_START, 0));
            z->work[2] = 0, z->work[3] = 0;
            z->mode[3] = 4;
            break;
          }
          z->work[2] = 0;
        }
        z->mode[3] = 5;
      }
      break;
    }
    case 4: {
      if (--z->work[2] == 0xFF) {
        CreateCyberSpaceElf(&z->pos, Zero_QueryUnusedSatelliteElves(z, z->work[3]), z->work[3] & 1);
        z->work[3]++;
        if (z->work[3] < Zero_QueryUnusedSatelliteElves(z, 0xFF)) {
          CreateCyberSpaceElf(&z->pos, Zero_QueryUnusedSatelliteElves(z, z->work[3]), z->work[3] & 1);
          z->work[3]++;
        }
        if (z->work[3] >= Zero_QueryUnusedSatelliteElves(z, 0xFF)) {
          z->mode[3]++;
          z->work[2] = 32;
        } else {
          u8 val = Zero_QueryUnusedSatelliteElves(z, 0xFF) - z->work[3];
          z->work[2] = val >> 1;
        }
      }
      break;
    }
    case 5: {
      if (--z->work[2] == 0xFF) {
        if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) ZERO_B4(z)->inCyberSpace = TRUE;
        SetSpriteAnimation(z, MOTION(CM051_ZERO_STANCE, 1));
        z->mode[3] = 10;
      }
      break;
    }
    case 10: {
      if (IsSpriteAnimEnd(z)) {
        z->mode[1] = ZERO_GROUND, z->mode[2] = GROUND_IDLE, z->mode[3] = IDLE_STEP_0;
        VELOCITY(z)->x = 0;
      }
      break;
    }
  }
}
