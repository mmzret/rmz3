#include "player/zero.h"

#include "camera.h"
#include "cyberelf.h"
#include "element.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/collision.h"
#include "player/zero_mode.h"
#include "progress.h"
#include "quake.h"
#include "score.h"
#include "sound.h"
#include "stage/twilight_desert.h"
#include "stagerun.h"
#include "vfx.h"
#include "vm.h"
#include "weapon.h"
#include "world.h"

static const PlayerFunc sZeroInputHandlers[12];
static const PlayerFunc sZeroUpdates[12];
static const PlayerFunc sZeroAttacks[4];

static void Zero_OnHit(HitboxBody*, Coords32*, Coords32*);

void Zero_InitKeyMap(Player*);
void Zero_ResetAttackState(Player*);

static void Zero_Init(Player*);
static void Zero_Update(Player*);

// キー入力の履歴を消す
void Zero_ClearInputHistory(Player* z) {
  s32 i;
  for (i = 0; i < ARRAY_COUNT(ZERO_B4(z)->input.history); i++) {
    ZERO_B4(z)->input.history[i] = 0;
  }
}

// 今フレームのキー入力を読み, 履歴を1つずらして先頭に積み, 押されたボタンを更新する
void Zero_UpdateKeyInput(Player* z) {
  u32 i;
  for (i = ARRAY_COUNT(ZERO_B4(z)->input.history) - 1; i > 0; i--) {
    ZERO_B4(z)->input.history[i] = ZERO_B4(z)->input.history[i - 1];
  }
  // イベントの印は履歴に残さない (その上位ビットはコマンド入力の印に使う)
  ZERO_B4(z)->input.history[0] = gStageRun.input & ~(KEY_EVENT | KEY_EVENT_WEAPON | KEY_EVENT_JUMP | KEY_EVENT_DASH);
  ZERO_B4(z)->input.pressed = (ZERO_B4(z)->input.raw ^ gStageRun.input) & gStageRun.input;
  ZERO_B4(z)->input.raw = gStageRun.input;
}

// 0x08028FD8
// 残差は 321/323 命令 (塊 9), 原典は衛星エルフの 2 つを ldrb/orrs/strb で書き, その 0xFF を関数の先頭で r7 に作る (|= ELF_NONE も u8 では定数の代入に畳まれる), EX スキルのループは読み書きのポインタ (r4/r6) が入れ替わる
// Tier A-C は試済 (モードの代入の順, ステータスのポインタ, ループ変数の共有で塊 16 → 9), 未: 先頭の 0xFF の出どころ
NON_MATCH static void Zero_Init(Player* z) {
#ifdef NONMATCHING_C
  u32 i;

  SET_PLAYER_ROUTINE(z, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(z);
  SetSpriteTableChara(z);
  z->flags |= DISPLAY;
  z->flags |= FLIPABLE;
  SetSpriteAnimation(z, MOTION(CM000_ZERO_NEUTRAL, 0));
  UpdateSpriteAnimation(z);
  // 床の上に降ろして置く, スクリプトのテンプレートが work[1] を立てたときはその場に置く
  if (z->work[1] == 0) {
    z->pos.y = Collision_FindFloorYTilesOnly(z->pos.x, z->pos.y);
  }
  INIT_BODY(z, gZeroHitboxDefs, 16, Zero_OnHit);
  Zero_InitKeyMap(z);
  VELOCITY(z)->x = 0;
  VELOCITY(z)->y = 0;
  UNK_COORD(z)->x = 0;
  UNK_COORD(z)->y = 0;

  // 地上で立っている状態から始める
  ZERO_B4(z)->prevMode = z->mode[1] = ZERO_GROUND;
  ZERO_B4(z)->prevPhase = z->mode[2] = GROUND_IDLE;
  z->mode[3] = IDLE_STEP_0;
  ZERO_B4(z)->unused_f0[0] = ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  ZERO_B4(z)->unused_f0[1] = ZERO_B4(z)->attackState8[1] = ATTACK_STEP_START;
  ZERO_B4(z)->unused_f0[2] = ZERO_B4(z)->attackState8[2] = 0;
  ZERO_B4(z)->unused_f0[3] = ZERO_B4(z)->attackState8[3] = 0;
  ZERO_B4(z)->sound = MUS_NONE;
  ZERO_B4(z)->mainCopy = ZERO_B4(z)->status.weapons[0];
  ZERO_B4(z)->subCopy = ZERO_B4(z)->status.weapons[1];

  // メインとサブに同じ武器が付いていたら, 衛星エルフと EX スキルを全部外す (通常のプレイでは起きない?)
  if (ZERO_B4(z)->status.weapons[0] == ZERO_B4(z)->status.weapons[1]) {
    u16 unlocked;
    ZERO_B4(z)->status.satelites[0] = ELF_NONE;
    ZERO_B4(z)->status.satelites[1] = ELF_NONE;

    unlocked = ZERO_B4(z)->status.unlockedExSkill;
    for (i = 0; i < 12; i++) {
      if (((unlocked & (1 << i)) >> i) && ((ZERO_B4(z)->status.exSkill & (1 << i)) >> i)) {
        ZERO_B4(z)->status.exSkill ^= (1 << i);
      }
    }
  }

  ZERO_B4(z)->shadow = NULL;
  ZERO_B4(z)->deltaX = 0;
  ZERO_B4(z)->softPlatform = FALSE;
  ZERO_B4(z)->softPlatformY = 0;
  ZERO_B4(z)->isAreaChange = FALSE;
  ZERO_B4(z)->airJumped = 0;
  ZERO_B4(z)->ripple = FALSE;
  ZERO_B4(z)->canSplashJump = FALSE;
  ZERO_B4(z)->slowdown = 0;
  ZERO_B4(z)->idleFrame = 0;
  ZERO_B4(z)->usingElf = ELF_NONE;
  ZERO_B4(z)->blown = FALSE;
  Zero_ResetAttackState(z);

  for (i = 0; i < ARRAY_COUNT(ZERO_B4(z)->colliderIDs); i++) {
    ZERO_B4(z)->colliderIDs[i] |= 0xFFFF;
  }
  ZERO_B4(z)->onGround = FALSE;
  ZERO_B4(z)->horizontalSlide = 0;
  ZERO_B4(z)->globbed = FALSE;
  if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
    ZERO_B4(z)->inCyberSpace = TRUE;
  } else {
    ZERO_B4(z)->inCyberSpace = FALSE;
  }
  ZERO_B4(z)->elfMotion = 0;
  ZERO_B4(z)->subtankFilledFrame = 0;
  ZERO_B4(z)->quicksandTimer = 0;
  ZERO_B4(z)->damagedThisFrame = FALSE;

  // 最大 HP がまだ無いか上限を超えていたら直し, HP を満タンにする
  if ((ZERO_B4(z)->status.maxHP == 0) || (ZERO_B4(z)->status.maxHP > Player_GetMaxHP(z))) {
    ZERO_B4(z)->status.maxHP = Player_GetMaxHP(z);
  }
  z->body.hp = ZERO_B4(z)->status.maxHP;

  // 付き従うもの (チャージのエフェクト, 衛星エルフ) を作り, 色と属性のグラフィックを読み込む
  CreateChargeEffect(z, CreateChargeEffect(z, NULL, 0), 1);
  CyberElf_CreateSatelite(z, SATELITES(z, 0), 0);
  CyberElf_CreateSatelite(z, SATELITES(z, 1), 1);
  Player_LoadZeroPalette((Entity*)z, GetZeroColor(z));
  Element_RequestGraphic(ZERO_B4(z)->status.element);
  Zero_Update(z);
#else
  INCFUNC("asm/func/Zero_Init.inc");
#endif
}

// 0x080292C0
// 残差は 795/806 命令 (塊 32), 原典は距離の判定 (abs(...) > PIXEL(16)) を符号で分けた両側で比べる (こちらは rsbs で 1 つにまとまる), 前のフレームの状態を書く所はアドレスを z からそれぞれ作る, ほかはレジスタの入れ替わり (sb/sl など)
// Tier A-B は試済 (座標の Coords32 での退避, 海面の比較の向き, 流砂の分岐の順, 落下判定の 3 分岐, IS_SOFT_PLATFORM, softPlatformY を u32, チャージセイバーの判定を 2 か所, elfMotion の 0 の書き直し, abs の引数の向き, 距離の判定を 1 つの条件に), 未: Tier C
NON_MATCH static void Zero_Update(Player* z) {
#ifdef NONMATCHING_C
  Coords32 prev = z->pos;

  if (!(z->flags & DISPLAY)) Player_ResetSatelliteElfPosition(z);

  if (ZERO_B4(z)->subtankFilledFrame > 0) {
    ZERO_B4(z)->subtankFilledFrame--;
    if (ZERO_B4(z)->subtankFilledFrame == 0) PlaySound(SE_SUBTANK_FILLED);
    return;
  }

  // 海に潜ったら海中の効果音を鳴らし, 上がったら止める
  if (ZERO_B4(z)->sound == MUS_NONE) {
    if ((z->mode[1] != ZERO_CYBER) && (gWorld.sea < z->pos.y - PIXEL(30))) {
      ZERO_B4(z)->sound = PlaySound(SE_IN_SEA);
    }
  } else if (gWorld.sea > z->pos.y) {
    StopSound(ZERO_B4(z)->sound);
    ZERO_B4(z)->sound = MUS_NONE;
  }

  ZERO_B4(z)->prevMode = z->mode[1];
  ZERO_B4(z)->prevPhase = z->mode[2];
  Zero_HandleInput(z);

  // 地形の効果 (トゲなど) と, 動く足場 (collider) に挟まれたかを調べる
  if (z->body.hp != 0) {
    u8 result = Player_ApplyTerrainEffects(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape]);
    if (result == 1) {
      InstantlyKilling(z);
    } else if (result == 2) {
      ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
      z->body.hp = 0;
      z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
    }

    if (z->body.hp != 0) {
      result = Player_MoveWithColliders(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape]);
      if (result == 1) {
        ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
        z->body.hp = 0;
        z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
      } else if (result == 2) {
        InstantlyKilling(z);
      }
      Player_CollectNearbyColliders(z);
    }
  }

  // 吹き飛ばされた勢いは空中とダメージ中だけ残る
  if ((z->mode[1] != ZERO_AIR) && (z->mode[1] != ZERO_DAMAGED)) {
    ZERO_B4(z)->blownSpeed = 0;
  }

  // 夕闇の砂漠で砂が流れ始めたら, 流砂に流される時間を数え始める
  if (ZERO_B4(z)->quicksandTimer != 0) {
    ZERO_B4(z)->quicksandTimer--;
  } else if (((gWorld.map.id & 0x7F) == ST_TWILIGHT_DESERT) && (TwilightDesert_IsSandShifting() != 0)) {
    ZERO_B4(z)->quicksandTimer = 16;
  }

  // 前のフレームの状態を残し, このフレームの分を戻しておく
  ZERO_B4(z)->prevCoord = z->pos;
  ZERO_B4(z)->prevMotion = MOTION_VALUE(z);
  ZERO_B4(z)->motionCmdIdx = z->motion.cmdIdx;
  ZERO_B4(z)->motionDuration = z->motion.duration;
  ZERO_B4(z)->prevBodyShape = ZERO_B4(z)->bodyShape;
  ZERO_B4(z)->bodyShape = BODY_SHAPE_STAND;
  if ((z->mode[1] != ZERO_DAMAGED) || (z->mode[2] != DAMAGED_START)) {
    ZERO_B4(z)->onGround = FALSE;
  }
  ZERO_B4(z)->animDisabled = FALSE;

  // ステージの下に落ちたら死ぬ (バード系の衛星エルフがいれば浮かび上がる)
  if (z->body.hp != 0) {
    u8 mode = z->mode[1];
    if ((mode != ZERO_DOOR_2D) && (mode != ZERO_DOOR_3D) && (mode != ZERO_TELEPORT)) {
      // 頭 (体の上端から 8 ピクセル上) が下端より下に出るか, 足元も頭もステージの外
      if ((z->pos.y - gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h - PIXEL(8) > ZERO_B4(z)->boundsY.max) || (IsOutOfStage(z->pos.x, z->pos.y) && IsOutOfStage(z->pos.x, z->pos.y - gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h - PIXEL(8)))) {
        TileAttr attr = Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y - PIXEL(30));
        if (attr & TATTR_ANTTRAP) {
          // 砂地獄に沈んだときはバード系のエルフも助けてくれない
          ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
          z->body.hp = 0;
          z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
        } else if ((SATELITES(z, 0) == ELF_BIRAID) || (SATELITES(z, 0) == ELF_BIRLEAF) || (SATELITES(z, 1) == ELF_BIRAID) || (SATELITES(z, 1) == ELF_BIRLEAF)) {
          z->mode[1] = ZERO_FLOAT, z->mode[2] = FLOAT_STEP_0;
        } else {
          ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
          z->body.hp = 0;
          z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
        }
      }
    }
  }

  // メニューを閉じた次のフレームまで外した武器のビットを残し, その次で消す
  if (ZERO_B4(z)->unequippedWeapons != 0) {
    if (ZERO_B4(z)->unequippedWeapons & UNEQUIPPED_MENU_CLOSED) {
      ZERO_B4(z)->unequippedWeapons ^= UNEQUIPPED_MENU_CLOSED;
    } else {
      ZERO_B4(z)->unequippedWeapons = 0;
    }
  }

  (sZeroInputHandlers[z->mode[1]])(z);

  // すり抜け床を抜け終えたら (足元がすり抜け床でなくなるか, 床から 32 ピクセル上に離れたら) すり抜けをやめる
  if (ZERO_B4(z)->softPlatform) {
    if (ZERO_B4(z)->softPlatformY < z->pos.y) {
      if (!IS_SOFT_PLATFORM(Collision_GetAttrAtTilesOnly(z->pos.x, z->pos.y))) {
        ZERO_B4(z)->softPlatform = FALSE;
      }
    }
    if (ZERO_B4(z)->softPlatformY - PIXEL(32) > z->pos.y) {
      ZERO_B4(z)->softPlatform = FALSE;
    }
  }

  if (z->mode[1] != ZERO_BINDED) {
    ZERO_B4(z)->struggleRequest = 0;
    ZERO_B4(z)->struggleMotion = 0;
  }
  // HP が尽きていたらダメージのモードで死なせる
  if ((z->mode[1] != ZERO_DAMAGED) && (z->body.hp == 0)) {
    z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
  }

  (sZeroUpdates[z->mode[1]])(z);
  ZERO_B4(z)->shieldGuardID = SHIELD_GUARD_NONE;

  // このフレームだけの制限を戻す, モードが変わったら攻撃を打ち切る (チャージセイバーは打ち切らずに印を残す)
  {
    bool8 carryOver = FALSE;
    if (ZERO_B4(z)->cannotShield) {
      if (z->mode[1] != ZERO_B4(z)->prevMode) {
        if (ZERO_B4(z)->chargeSaber != 0) {
          carryOver = TRUE;
        } else {
          ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;  // 空中で斬っている途中に着地したときなど
        }
      } else if ((z->mode[1] == ZERO_GROUND) && (z->mode[2] != ZERO_B4(z)->prevPhase)) {
        if (ZERO_B4(z)->chargeSaber != 0) {
          carryOver = TRUE;
        } else {
          ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
        }
      }
    }
    ZERO_B4(z)->cannotMove = FALSE;
    ZERO_B4(z)->cannotDash = FALSE;
    ZERO_B4(z)->cannotShield = FALSE;
    ZERO_B4(z)->restrictB3 = FALSE;
    ZERO_B4(z)->chargeSaber = 0;
    ZERO_B4(z)->chargeSaberCarryOver = carryOver;
    ZERO_B4(z)->rodID = ROD_ID_NONE;
    ZERO_B4(z)->shieldThrowID = SHIELD_THROW_NONE;
    if (ZERO_B4(z)->rodToggle != 0) ZERO_B4(z)->rodToggle--;
  }

  // シャドウダッシュ中のダッシュはシャドウダッシュの体のままにする
  if ((((ZERO_B4(z)->bodyShape == BODY_SHAPE_DASH) && (!((ZERO_B4(z)->input).raw & KEY_EVENT))) && (((FOOT(z) == FOOT_CHIP_SHADOW) || (FOOT(z) == FOOT_CHIP_ULTIMA)))) && (ZERO_B4(z)->prevBodyShape == BODY_SHAPE_SHADOW)) {
    ZERO_B4(z)->bodyShape = BODY_SHAPE_SHADOW;
  }

  // 攻撃できるモードなら攻撃を進め, エルフを使ったモーションが終わったら衛星エルフを出し直す
  if (z->mode[1] < ARRAY_COUNT(sZeroAttacks)) {
    (sZeroAttacks[z->mode[1]])(z);
    if (ZERO_B4(z)->elfMotion != 0) {
      ZERO_B4(z)->elfMotion--;
      if (ZERO_B4(z)->elfMotion == 0) {
        ZERO_B4(z)->elfMotion = 0;
        CyberElf_CreateSatelite(z, SATELITES(z, 0), 0);
        CyberElf_CreateSatelite(z, SATELITES(z, 1), 1);
      }
    }
  } else {
    ZERO_B4(z)->attackState8[0] = ATTACK_STATE_INIT;
  }
  ZERO_B4(z)->mainAttacking = FALSE;
  ZERO_B4(z)->subAttacking = FALSE;

  // 体の形が変わったら当たり判定とパレットを替える
  if (ZERO_B4(z)->prevBodyShape != ZERO_B4(z)->bodyShape) {
    Hitbox_SetDefs(&z->body, &gZeroHitboxDefs[ZERO_B4(z)->bodyShape]);
    if (ZERO_B4(z)->bodyShape == BODY_SHAPE_SHADOW) {
      Player_LoadShadowDashPalette(z, GetZeroColor(z));
    } else {
      Player_LoadZeroPalette((Entity*)z, GetZeroColor(z));
    }
  }

  // 画面の範囲に押し込まれて潰れたら死ぬ
  if ((z->mode[1] != ZERO_DOOR_2D) && (z->mode[1] != ZERO_DOOR_3D) && (z->mode[1] != ZERO_TELEPORT)) {
    if (Player_ClampToBounds(z, &gZeroTerrainBoxes[ZERO_B4(z)->bodyShape], TRUE)) {
      ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
      z->body.hp = 0;
      z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
      z->pos = prev;
    }
  }

  // 海面をまたいでいたら水しぶきを出す
  if (!ZERO_B4(z)->ripple) {
    if (z->pos.y - (gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h >> 1) > gWorld.sea) {
      if (z->pos.y - gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h < gWorld.sea) {
        CreateRipple(z, 1);
      }
    } else if (z->pos.y > gWorld.sea) {
      CreateRipple(z, 0);
    }
  }
  ZERO_B4(z)->canSplashJump = FALSE;

  // 1 フレームで 16 ピクセルより大きく押し動かされたら (地形に挟まれたなど) 死ぬ, 横はイベント中を除く
  if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && (z->body.hp != 0) && (abs(prev.x - z->pos.x) > PIXEL(16))) {
    ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
    z->body.hp = 0;
    z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
    z->pos = prev;
  }
  if (ZERO_B4(z)->pushedOut && (z->body.hp != 0) && (abs(prev.y - z->pos.y) > PIXEL(16))) {
    ZERO_B4(z)->attackedFromRight = (z->flags & X_FLIP) != 0;
    z->body.hp = 0;
    z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
    z->pos = prev;
  }

  if (!ZERO_B4(z)->animDisabled) UpdateSpriteAnimation(z);
  setStageElfFlags(z);
  ZERO_B4(z)->damagedThisFrame = FALSE;
  ZERO_B4(z)->deltaX = z->pos.x - prev.x;
#else
  INCFUNC("asm/func/Zero_Update.inc");
#endif
}

// 0x080299DC
// ゼロの死亡はダメージのモード (ZERO_DAMAGED) で扱うので空
static void Zero_Die(Player* z) {}

// 0x080299E0
// 海中の効果音を止めてからゼロを消す
static void Zero_Disappear(Player* z) {
  if (ZERO_B4(z)->sound != MUS_NONE) {
    StopSound(ZERO_B4(z)->sound);
    ZERO_B4(z)->sound = MUS_NONE;
  }
  RemovePlayer((Entity*)z);
}

// 0x08029A10
// ゼロが攻撃を受けたとき, ダメージを記録し, 捕まったなら拘束へ, 白くなる (ダメージを受けた) ならダメージのモードへ移る
static void Zero_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Player* z = (Player*)body->owner;
  Entity* attacker = (Entity*)body->opponent->owner;

  if (body->hitStatus & BODY_STATUS_WHITE) {
    MissionScore_AddDamage(Hitbox_CalcDamage(body->opponent, body));
    ZERO_B4(z)->damagedThisFrame = TRUE;
  }

  // 生きていれば, 拘束中はそのまま, 捕まったら拘束される
  if (!(body->hitStatus & BODY_STATUS_DEAD)) {
    if (z->mode[1] == ZERO_BINDED) {
      return;
    }
    if (body->hitStatus & BODY_STATUS_BOUND) {
      ZERO_B4(z)->attackedFromRight = attacker->pos.x > z->pos.x;
      z->mode[1] = ZERO_BINDED, z->mode[2] = BINDED_START;
      return;
    }
  }

  // 扉をくぐっている間とサイバー空間の扉の中はのけぞらない
  if (body->hitStatus & BODY_STATUS_WHITE) {
    if ((z->mode[1] != ZERO_DOOR_2D) && (z->mode[1] != ZERO_CYBER)) {
      ZERO_B4(z)->attackedFromRight = attacker->pos.x > z->pos.x;
      z->mode[1] = ZERO_DAMAGED, z->mode[2] = DAMAGED_START;
    }
  }
}

void Zero_HandleGroundInput(Player*);
void Zero_HandleAirInput(Player*);
void Zero_HandleWallInput(Player*);
void Zero_HandleLadderInput(Player*);
void Zero_HandleDamagedInput(Player*);
void Zero_HandleDoor2DInput(Player*);
void Zero_HandleDoor3DInput(Player*);
void Zero_HandleBindedInput(Player*);
void Zero_HandleFloatInput(Player*);
void Zero_HandleTalkInput(Player*);
void Zero_HandleTeleportInput(Player*);
void Zero_HandleCyberInput(Player*);

// モード (z->mode[1]) ごとの入力の処理
static const PlayerFunc sZeroInputHandlers[12] = {
    [ZERO_GROUND] = Zero_HandleGroundInput,
    [ZERO_AIR] = Zero_HandleAirInput,
    [ZERO_WALL] = Zero_HandleWallInput,
    [ZERO_LADDER] = Zero_HandleLadderInput,
    [ZERO_DAMAGED] = Zero_HandleDamagedInput,
    [ZERO_DOOR_2D] = Zero_HandleDoor2DInput,
    [ZERO_DOOR_3D] = Zero_HandleDoor3DInput,
    [ZERO_BINDED] = Zero_HandleBindedInput,
    [ZERO_FLOAT] = Zero_HandleFloatInput,
    [ZERO_TALK] = Zero_HandleTalkInput,
    [ZERO_TELEPORT] = Zero_HandleTeleportInput,
    [ZERO_CYBER] = Zero_HandleCyberInput,
};

// モード (z->mode[1]) ごとの動きの処理
static const PlayerFunc sZeroUpdates[12] = {
    [ZERO_GROUND] = Zero_UpdateGround,
    [ZERO_AIR] = Zero_UpdateAir,
    [ZERO_WALL] = Zero_UpdateWall,
    [ZERO_LADDER] = Zero_UpdateLadder,
    [ZERO_DAMAGED] = Zero_UpdateDamaged,
    [ZERO_DOOR_2D] = Zero_UpdateDoor2D,
    [ZERO_DOOR_3D] = Zero_UpdateDoor3D,
    [ZERO_BINDED] = Zero_UpdateBinded,
    [ZERO_FLOAT] = Zero_UpdateFloat,
    [ZERO_TALK] = Zero_UpdateTalk,
    [ZERO_TELEPORT] = Zero_UpdateTeleport,
    [ZERO_CYBER] = Zero_UpdateCyberDoor,
};  // 0x0835E420

void Zero_UpdateGroundAttack(Player*);
void Zero_UpdateAirAttack(Player*);
void Zero_UpdateWallAttack(Player*);
void Zero_UpdateLadderAttack(Player*);

// 攻撃できるモード (z->mode[1]) ごとの攻撃の処理
static const PlayerFunc sZeroAttacks[4] = {
    [ZERO_GROUND] = Zero_UpdateGroundAttack,
    [ZERO_AIR] = Zero_UpdateAirAttack,
    [ZERO_WALL] = Zero_UpdateWallAttack,
    [ZERO_LADDER] = Zero_UpdateLadderAttack,
};

const PlayerRoutine gZeroRoutine = {
    [ENTITY_INIT] = (void*)Zero_Init,
    [ENTITY_UPDATE] = (void*)Zero_Update,
    [ENTITY_DIE] = (void*)Zero_Die,
    [ENTITY_DISAPPEAR] = (void*)Zero_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};
