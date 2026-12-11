#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "weapon.h"

// 入力履歴 (PlayerInputState.history) に立てる印, コマンドダッシュが成立したかダッシュを続けたフレーム
// 履歴にはイベントの印 (KEY_EVENT など) を残さないので, その上位ビットを使う
#define COMMAND_DASH (1 << 12)

#define COMMAND_DASH_FRAMES 28  // コマンドダッシュが続くフレーム数
#define COMMAND_FRAMES 10       // コマンド入力が次の段を待つフレーム数, 成立してからもこの間はコマンドが入ったままになる

static void Zero_TryCommandDash(Player* z);

static bool32 Zero_UpdateCommandDownForward(Player* z);
static bool32 Zero_UpdateCommandDownForward2(Player* z);
static bool32 Zero_UpdateCommandForwardUp(Player* z);
static bool32 Zero_UpdateCommandForwardDown(Player* z);

// ボタン設定からキーの割り当てを決め, 入力の状態 (履歴とコマンド入力) を消す
void Zero_InitKeyMap(Player* z) {
  Zero_ClearInputHistory(z);

  if (ZERO_B4(z)->status.keyConfig.btnMode == BTN_MODE_TYPE_A) {
    ZERO_B4(z)->input.map.jump = A_BUTTON;
    ZERO_B4(z)->input.map.dash = L_BUTTON;
    ZERO_B4(z)->input.map.main = B_BUTTON;
    ZERO_B4(z)->input.map.sub = R_BUTTON;

  } else if (ZERO_B4(z)->status.keyConfig.btnMode == BTN_MODE_TYPE_B) {
    ZERO_B4(z)->input.map.jump = A_BUTTON;
    ZERO_B4(z)->input.map.dash = R_BUTTON;
    ZERO_B4(z)->input.map.main = B_BUTTON;
    ZERO_B4(z)->input.map.sub = L_BUTTON;

  } else {
    ZERO_B4(z)->input.map.jump = ZERO_B4(z)->status.keyConfig.keys.jump;
    ZERO_B4(z)->input.map.dash = ZERO_B4(z)->status.keyConfig.keys.dash;
    ZERO_B4(z)->input.map.main = ZERO_B4(z)->status.keyConfig.keys.main;
    ZERO_B4(z)->input.map.sub = ZERO_B4(z)->status.keyConfig.keys.sub;
  }
  ZERO_B4(z)->input.pad = 0;
  ZERO_B4(z)->input.commandDashTimer = 0;

  ZERO_B4(z)->input.cmdDownForward.timer = 0;
  ZERO_B4(z)->input.cmdDownForward.step = COMMAND_STEP_FIRST;

  ZERO_B4(z)->input.cmdDownForward2.timer = 0;
  ZERO_B4(z)->input.cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;

  ZERO_B4(z)->input.cmdForwardUp.timer = 0;
  ZERO_B4(z)->input.cmdForwardUp.step = COMMAND_STEP_FIRST;

  ZERO_B4(z)->input.cmdForwardDown.timer = 0;
  ZERO_B4(z)->input.cmdForwardDown.step = COMMAND_STEP_FIRST;
}

// ボタン入力を PAD_* に変換し, 武器のチャージとコマンド入力を更新する
// 残差は 1018/1059 命令 (塊 97), 原典は前のフレームの raw を sb と r8 の 2 つに持ち (同じ値の変数を 2 つ取ると形は合うが不自然なので採らない), 武器の処理の前で z+0xB4 を sl に取って head などをそこから読む, 0 を持つレジスタが分岐ごとに違うので共通の末尾がまとまらない (こちらはまとまる)
// Tier A-B は試済 (武器のボタンの強制を 2 文の |= に, 前のフレームの raw を 2 つの変数に, PlayerStatus* を途中で取る (不自然)), 未: Tier C
NON_MATCH void Zero_HandleInput(Player* z) {
#ifdef NONMATCHING_C
  InputBits prevRaw = ZERO_B4(z)->input.raw;
  u8 prevMainCharge = ZERO_B4(z)->status.charge[0];
  u8 prevSubCharge = ZERO_B4(z)->status.charge[1];
  PlayerInput prevPad;

  Zero_UpdateKeyInput(z);
  ZERO_B4(z)->mainChargeFrame = ZERO_B4(z)->status.charge[0];
  ZERO_B4(z)->subChargeFrame = ZERO_B4(z)->status.charge[1];

  // 十字キー, ジャンプ, ダッシュ
  prevPad = ZERO_B4(z)->input.pad;
  ZERO_B4(z)->input.pad = 0;
  ZERO_B4(z)->input.pad |= ZERO_B4(z)->input.raw & (DPAD_RIGHT | DPAD_LEFT | DPAD_UP | DPAD_DOWN);
  ZERO_B4(z)->input.pad |= (ZERO_B4(z)->input.pressed & (DPAD_RIGHT | DPAD_LEFT | DPAD_UP | DPAD_DOWN)) << 4;
  if (ZERO_B4(z)->input.raw & ZERO_B4(z)->input.map.jump) {
    ZERO_B4(z)->input.pad |= PAD_JUMP;
    if (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.jump) {
      ZERO_B4(z)->input.pad |= PAD_JUMP_NEW;
    }
  }
  if (ZERO_B4(z)->input.raw & ZERO_B4(z)->input.map.dash) {
    ZERO_B4(z)->input.pad |= PAD_DASH;
    if (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.dash) {
      ZERO_B4(z)->input.pad |= PAD_DASH_NEW;
    }
  }

  // 武器のボタンとチャージ
  if (ZERO_B4(z)->input.raw & KEY_EVENT) {
    // イベントで入力を強制されている, 押されていた武器のボタンはそのまま押し続けていることにする
    if (ZERO_B4(z)->input.raw & KEY_EVENT_WEAPON) {
      ZERO_B4(z)->input.pad |= PAD_SUB;
      ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
    }
    if (ZERO_B4(z)->input.raw & KEY_EVENT_DASH) {
      ZERO_B4(z)->input.pad |= PAD_DASH | PAD_DASH_NEW;
      if (ZERO_B4(z)->input.commandDashTimer == 0) {
        ZERO_B4(z)->input.commandDashTimer = COMMAND_DASH_FRAMES;
      }
    }
    if (ZERO_B4(z)->input.raw & KEY_EVENT_JUMP) {
      ZERO_B4(z)->input.pad |= PAD_JUMP | PAD_JUMP_NEW;
    }
    if (ZERO_B4(z)->status.keyConfig.attackMode == ATTACK_MODE_TYPE_B) {
      if (!ZERO_B4(z)->mainAttacking) {
        if (prevPad & PAD_MAIN) {
          ZERO_B4(z)->input.pad |= PAD_MAIN;
          ZERO_B4(z)->status.charge[0]++;
        }
      } else {
        ZERO_B4(z)->status.charge[0] = 0;
      }
      if (!ZERO_B4(z)->subAttacking) {
        if (prevPad & PAD_SUB) {
          ZERO_B4(z)->input.pad |= PAD_SUB;
          ZERO_B4(z)->status.charge[1]++;
        }
      } else {
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else {
      // タイプA と タイプC はメインとサブのチャージを一緒に溜める
      if (!ZERO_B4(z)->mainAttacking && (prevPad & PAD_MAIN)) {
        ZERO_B4(z)->input.pad |= PAD_MAIN;
        ZERO_B4(z)->status.charge[1]++;
        ZERO_B4(z)->status.charge[0]++;
      }
      if (!ZERO_B4(z)->subAttacking && (prevPad & PAD_SUB)) {
        ZERO_B4(z)->input.pad |= PAD_SUB;
        ZERO_B4(z)->status.charge[1]++;
        ZERO_B4(z)->status.charge[0]++;
      }
    }
  } else if (prevRaw & KEY_EVENT) {
    // 強制が解けた最初のフレーム
    if (!ZERO_B4(z)->mainAttacking && (prevPad & PAD_MAIN)) {
      ZERO_B4(z)->input.pad |= PAD_MAIN;
      ZERO_B4(z)->status.charge[1]++;
      ZERO_B4(z)->status.charge[0]++;
    }
    if (!ZERO_B4(z)->subAttacking && (prevPad & PAD_SUB)) {
      ZERO_B4(z)->input.pad |= PAD_SUB;
      ZERO_B4(z)->status.charge[1]++;
      ZERO_B4(z)->status.charge[0]++;
    }
  } else if (ZERO_B4(z)->status.keyConfig.attackMode == ATTACK_MODE_TYPE_A) {
    // メインのボタンで撃ち, サブのボタンを押しながらならサブウェポンを使う
    if (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.main) {
      if (ZERO_B4(z)->input.map.sub & ZERO_B4(z)->input.raw) {
        ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
        ZERO_B4(z)->status.charge[1] = 0;
      } else {
        ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
        ZERO_B4(z)->status.charge[0] = 0;
      }
      if (ZERO_B4(z)->status.head != HEAD_CHIP_AUTOCHARGE) {
        ZERO_B4(z)->status.charge[0] = 0;
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else if (ZERO_B4(z)->input.map.main & ZERO_B4(z)->input.raw) {
      if (ZERO_B4(z)->input.map.sub & ZERO_B4(z)->input.raw) {
        ZERO_B4(z)->input.pad |= PAD_SUB;
      } else {
        ZERO_B4(z)->input.pad |= PAD_MAIN;
      }
      if (!ZERO_B4(z)->mainAttacking) {
        ZERO_B4(z)->status.charge[0]++;
      } else {
        ZERO_B4(z)->status.charge[0] = 0;
      }
      if (!ZERO_B4(z)->subAttacking) {
        ZERO_B4(z)->status.charge[1]++;
      } else {
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else if (ZERO_B4(z)->status.head == HEAD_CHIP_AUTOCHARGE) {
      // オートチャージは離しても溜めたチャージを残し, 押していたボタンを離したときだけ撃つ
      if (ZERO_B4(z)->input.map.main & prevRaw) {
        if (ZERO_B4(z)->input.map.sub & ZERO_B4(z)->input.raw) {
          if (Zero_GetWeaponCharge(z, TRUE)) {
            ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
            ZERO_B4(z)->status.charge[1] = 0;
          }
        } else {
          if (Zero_GetWeaponCharge(z, FALSE)) {
            ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
            ZERO_B4(z)->status.charge[0] = 0;
          }
        }
      }
    } else {
      // ボタンを離したとき, チャージが溜まっていれば撃つ
      if (ZERO_B4(z)->input.map.sub & ZERO_B4(z)->input.raw) {
        if (Zero_GetWeaponCharge(z, TRUE)) {
          ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
        }
      } else {
        if (Zero_GetWeaponCharge(z, FALSE)) {
          ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
        }
      }
      ZERO_B4(z)->status.charge[0] = 0;
      ZERO_B4(z)->status.charge[1] = 0;
    }
  } else if (ZERO_B4(z)->status.keyConfig.attackMode == ATTACK_MODE_TYPE_B) {
    // メインのボタンでメインウェポン, サブのボタンでサブウェポン, チャージも別々に溜める
    if (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.main) {
      ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
      ZERO_B4(z)->status.charge[0] = 0;
    } else if (ZERO_B4(z)->input.raw & ZERO_B4(z)->input.map.main) {
      ZERO_B4(z)->input.pad |= PAD_MAIN;
      if (!ZERO_B4(z)->mainAttacking) {
        ZERO_B4(z)->status.charge[0]++;
      } else {
        ZERO_B4(z)->status.charge[0] = 0;
      }
    } else if (ZERO_B4(z)->status.head == HEAD_CHIP_AUTOCHARGE) {
      if ((ZERO_B4(z)->input.map.main & prevRaw) && Zero_GetWeaponCharge(z, FALSE)) {
        ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
        ZERO_B4(z)->status.charge[0] = 0;
      }
    } else {
      if (Zero_GetWeaponCharge(z, FALSE)) {
        ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
      }
      ZERO_B4(z)->status.charge[0] = 0;
    }

    if (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.sub) {
      ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
      ZERO_B4(z)->status.charge[1] = 0;
    } else if (ZERO_B4(z)->input.raw & ZERO_B4(z)->input.map.sub) {
      ZERO_B4(z)->input.pad |= PAD_SUB;
      if (!ZERO_B4(z)->subAttacking) {
        ZERO_B4(z)->status.charge[1]++;
      } else {
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else if (ZERO_B4(z)->status.head == HEAD_CHIP_AUTOCHARGE) {
      if ((ZERO_B4(z)->input.map.sub & prevRaw) && Zero_GetWeaponCharge(z, TRUE)) {
        ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else {
      if (Zero_GetWeaponCharge(z, TRUE)) {
        ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
      }
      ZERO_B4(z)->status.charge[1] = 0;
    }
  } else {
    // タイプC, サブのボタンでメインのボタンの武器を切り替える
    if ((z->mode[1] < ZERO_TALK) && (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.sub)) {
      PlaySound(SE_TOGGLE);
      ZERO_B4(z)->status.keyConfig.typeCWeapon ^= 1;
    }
    if (ZERO_B4(z)->input.pressed & ZERO_B4(z)->input.map.main) {
      if (ZERO_B4(z)->status.keyConfig.typeCWeapon) {
        ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
        ZERO_B4(z)->status.charge[1] = 0;
      } else {
        ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
        ZERO_B4(z)->status.charge[0] = 0;
      }
      if (ZERO_B4(z)->status.head != HEAD_CHIP_AUTOCHARGE) {
        ZERO_B4(z)->status.charge[0] = 0;
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else if (ZERO_B4(z)->input.raw & ZERO_B4(z)->input.map.main) {
      if (ZERO_B4(z)->status.keyConfig.typeCWeapon) {
        ZERO_B4(z)->input.pad |= PAD_SUB;
      } else {
        ZERO_B4(z)->input.pad |= PAD_MAIN;
      }
      if (!ZERO_B4(z)->mainAttacking) {
        ZERO_B4(z)->status.charge[0]++;
      } else {
        ZERO_B4(z)->status.charge[0] = 0;
      }
      if (!ZERO_B4(z)->subAttacking) {
        ZERO_B4(z)->status.charge[1]++;
      } else {
        ZERO_B4(z)->status.charge[1] = 0;
      }
    } else if (ZERO_B4(z)->status.head == HEAD_CHIP_AUTOCHARGE) {
      if (ZERO_B4(z)->input.map.main & prevRaw) {
        if (ZERO_B4(z)->status.keyConfig.typeCWeapon) {
          if (Zero_GetWeaponCharge(z, TRUE)) {
            ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
            ZERO_B4(z)->status.charge[1] = 0;
          }
        } else {
          if (Zero_GetWeaponCharge(z, FALSE)) {
            ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
            ZERO_B4(z)->status.charge[0] = 0;
          }
        }
      }
    } else {
      if (ZERO_B4(z)->status.keyConfig.typeCWeapon) {
        if (Zero_GetWeaponCharge(z, TRUE)) {
          ZERO_B4(z)->input.pad |= PAD_SUB_NEW;
        }
      } else {
        if (Zero_GetWeaponCharge(z, FALSE)) {
          ZERO_B4(z)->input.pad |= PAD_MAIN_NEW;
        }
      }
      ZERO_B4(z)->status.charge[0] = 0;
      ZERO_B4(z)->status.charge[1] = 0;
    }
  }

  // コマンド入力
  Zero_TryCommandDash(z);
  if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_ULTIMATE) {
    Zero_UpdateCommandDownForward(z);
    Zero_UpdateCommandDownForward2(z);
    Zero_UpdateCommandForwardUp(z);
    Zero_UpdateCommandForwardDown(z);
  }

  // オートチャージ: ボタンを押していなくてもチャージを溜める
  if (!(ZERO_B4(z)->input.raw & KEY_EVENT) && (ZERO_B4(z)->status.head == HEAD_CHIP_AUTOCHARGE)) {
    if ((prevMainCharge == ZERO_B4(z)->status.charge[0]) && !ZERO_B4(z)->mainAttacking) {
      ZERO_B4(z)->status.charge[0]++;
    }
    if ((prevSubCharge == ZERO_B4(z)->status.charge[1]) && !ZERO_B4(z)->subAttacking) {
      ZERO_B4(z)->status.charge[1]++;
    }
  }

  // チャージの上限
  if (z->mode[1] == ZERO_TALK) {
    ZERO_B4(z)->status.charge[0] = 0;
    ZERO_B4(z)->status.charge[1] = 0;
  } else if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_HARD) {
    // ハードモードではバスターはセミチャージまで, セイバーはチャージできない
    switch (ZERO_B4(z)->status.weapons[0]) {
      case WEAPON_BUSTER: {
        if (ZERO_B4(z)->status.charge[0] > 40) {
          ZERO_B4(z)->status.charge[0] = 40;
        }
        break;
      }
      case WEAPON_SABER: {
        ZERO_B4(z)->status.charge[0] = 0;
        break;
      }
      case WEAPON_ROD:
      case WEAPON_SHIELD: {
        if (ZERO_B4(z)->status.charge[0] > 200) {
          ZERO_B4(z)->status.charge[0] = 200;
        }
        break;
      }
    }
    switch (ZERO_B4(z)->status.weapons[1]) {
      case WEAPON_BUSTER: {
        if (ZERO_B4(z)->status.charge[1] > 40) {
          ZERO_B4(z)->status.charge[1] = 40;
        }
        break;
      }
      case WEAPON_SABER: {
        ZERO_B4(z)->status.charge[1] = 0;
        break;
      }
      case WEAPON_ROD:
      case WEAPON_SHIELD: {
        if (ZERO_B4(z)->status.charge[1] > 200) {
          ZERO_B4(z)->status.charge[1] = 200;
        }
        break;
      }
    }
  } else {
    if (ZERO_B4(z)->status.charge[0] > 200) {
      ZERO_B4(z)->status.charge[0] = 200;
    }
    if (ZERO_B4(z)->status.charge[1] > 200) {
      ZERO_B4(z)->status.charge[1] = 200;
    }
  }

  // メインとサブが同じ武器ならサブのチャージは使わない
  if (ZERO_B4(z)->status.weapons[0] == ZERO_B4(z)->status.weapons[1]) {
    ZERO_B4(z)->status.charge[1] = 0;
  }
#else
  INCFUNC("asm/func/Zero_HandleInput.inc");
#endif
}

// コマンドダッシュ(十字キー2回押し)
static void Zero_TryCommandDash(Player* z) {
  u8 i, j;

  if (ZERO_B4(z)->input.commandDashTimer != 0) {
    // コマンドダッシュ中は左右を押している間だけダッシュを続ける
    ZERO_B4(z)->input.commandDashTimer--;
    ZERO_B4(z)->input.history[0] |= COMMAND_DASH;
    if (ZERO_B4(z)->input.raw & (DPAD_RIGHT | DPAD_LEFT)) {
      ZERO_B4(z)->input.pad |= PAD_DASH;
    } else {
      ZERO_B4(z)->input.commandDashTimer = 0;
    }
  } else if (ZERO_B4(z)->input.pressed & DPAD_RIGHT) {
    // 直近 9 フレームの間に → を離して押し直したか調べる
    for (i = 1; i < 10; i++) {
      if (ZERO_B4(z)->input.history[i] & COMMAND_DASH) {
        return;
      }
      if (ZERO_B4(z)->input.history[i] & DPAD_LEFT) {
        return;
      }
      if (ZERO_B4(z)->input.history[i] & DPAD_RIGHT) {
        for (j = i; j < i + 10; j++) {
          if (!(ZERO_B4(z)->input.history[j] & DPAD_RIGHT)) {
            ZERO_B4(z)->input.history[0] |= COMMAND_DASH;
            ZERO_B4(z)->input.pad |= PAD_DASH_NEW;
            ZERO_B4(z)->input.commandDashTimer = COMMAND_DASH_FRAMES;
          }
        }
        return;
      }
    }
    ZERO_B4(z)->input.commandDashTimer = 0;
  } else if (ZERO_B4(z)->input.pressed & DPAD_LEFT) {
    // ← は → より 1 フレーム長く調べる
    for (i = 1; i < 11; i++) {
      if (ZERO_B4(z)->input.history[i] & COMMAND_DASH) {
        return;
      }
      if (ZERO_B4(z)->input.history[i] & DPAD_RIGHT) {
        return;
      }
      if (ZERO_B4(z)->input.history[i] & DPAD_LEFT) {
        for (j = i; j < i + 11; j++) {
          if (!(ZERO_B4(z)->input.history[j] & DPAD_LEFT)) {
            ZERO_B4(z)->input.history[0] |= COMMAND_DASH;
            ZERO_B4(z)->input.pad |= PAD_DASH_NEW;
            ZERO_B4(z)->input.commandDashTimer = COMMAND_DASH_FRAMES;
          }
        }
        return;
      }
    }
    ZERO_B4(z)->input.commandDashTimer = 0;
  } else {
    ZERO_B4(z)->input.commandDashTimer = 0;
  }
}

bool8 Zero_IsButtonMashed(Player* z) {
  if (Player_CountButtonMashing(z) != 0) {
    return TRUE;
  }
  return FALSE;
}

// ロッドの攻撃ボタンが直近 32 フレームで押された回数を数える (連打の判定に使う)
// 0x080338CC
u8 Zero_CountRodButton(Player* z, bool8 isSubWeapon) {
  u8 i, count;
  InputBits button;

  if (!isSubWeapon) {
    button = ZERO_B4(z)->input.map.main;
  } else {
    // ロッドがサブウェポンのときは、アタックモードによってメインとサブのどちらのボタンでカウントするか変わる
    u8 mode = ZERO_B4(z)->status.keyConfig.attackMode;
    if (mode == ATTACK_MODE_TYPE_A) {  // サブウェポンはサブ+メインのボタン
      button = ZERO_B4(z)->input.map.main;
    } else if (mode == ATTACK_MODE_TYPE_B) {  // サブウェポンはサブのボタン
      button = ZERO_B4(z)->input.map.sub;
    } else {  // タイプC, サブのボタンで切り替えてメインのボタンで使う
      button = ZERO_B4(z)->input.map.main;
    }
  }

  count = 0;
  for (i = 0; i < 32; i++) {
    if ((ZERO_B4(z)->input.history[i] & button) && !(ZERO_B4(z)->input.history[i + 1] & button)) {
      count++;
    }
  }
  return count;
}

// ボタン設定とアタックモードを設定する, タイプA と タイプB のボタン設定ではキーの割り当ても決める
static void UNUSED Zero_SetKeyConfig(Player* z, u8 btnMode, u8 attackMode) {
  ZERO_B4(z)->status.keyConfig.btnMode = btnMode;
  if (btnMode == BTN_MODE_TYPE_A) {
    ZERO_B4(z)->input.map.jump = A_BUTTON;
    ZERO_B4(z)->input.map.dash = L_BUTTON;
    ZERO_B4(z)->input.map.main = B_BUTTON;
    ZERO_B4(z)->input.map.sub = R_BUTTON;
  } else if (btnMode == BTN_MODE_TYPE_B) {
    ZERO_B4(z)->input.map.jump = A_BUTTON;
    ZERO_B4(z)->input.map.dash = R_BUTTON;
    ZERO_B4(z)->input.map.main = B_BUTTON;
    ZERO_B4(z)->input.map.sub = L_BUTTON;
  }
  ZERO_B4(z)->status.keyConfig.attackMode = attackMode;
}

// アルティメットモードの ↓→ のコマンド入力を 1 フレーム分進め, 成立していれば TRUE を返す
static bool32 Zero_UpdateCommandDownForward(Player* z) {
  switch (ZERO_B4(z)->input.cmdDownForward.step) {
    case COMMAND_STEP_FIRST: {
      // ↓ だけ (左右を含まない)
      if (ZERO_B4(z)->input.raw & (DPAD_RIGHT | DPAD_LEFT)) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        ZERO_B4(z)->input.cmdDownForward.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward.step++;
      }
      break;
    }
    case COMMAND_STEP_MIDDLE: {
      // 時間内に ↓ か → か ← (斜めでもよい)
      if (ZERO_B4(z)->input.cmdDownForward.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        ZERO_B4(z)->input.cmdDownForward.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdDownForward.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdDownForward.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward.step++;
      }
      break;
    }
    case COMMAND_STEP_LAST: {
      // 時間内に → か ← (↓ を含まない), その向きを覚える
      if (ZERO_B4(z)->input.cmdDownForward.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdDownForward.isDirRight = TRUE;
        ZERO_B4(z)->input.cmdDownForward.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdDownForward.isDirRight = FALSE;
        ZERO_B4(z)->input.cmdDownForward.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward.step++;
      }
      break;
    }
    case COMMAND_STEP_DONE: {
      // 成立してから COMMAND_FRAMES の間 TRUE を返す
      if (ZERO_B4(z)->input.cmdDownForward.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward.step = COMMAND_STEP_FIRST;
        return FALSE;
      }
      return TRUE;
    }
    default: {
      ZERO_B4(z)->input.cmdDownForward.step = COMMAND_STEP_FIRST;
      break;
    }
  }
  return FALSE;
}

// アルティメットモードの ↓→↓→ のコマンド入力を 1 フレーム分進め, 成立していれば TRUE を返す
static bool32 Zero_UpdateCommandDownForward2(Player* z) {
  switch (ZERO_B4(z)->input.cmdDownForward2.step) {
    case DOWN_FORWARD2_STEP_DOWN:
    case DOWN_FORWARD2_STEP_DOWN_2: {
      // ↓ だけ (左右を含まない)
      if (ZERO_B4(z)->input.cmdDownForward2.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;
      }
      if (ZERO_B4(z)->input.raw & (DPAD_RIGHT | DPAD_LEFT)) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        ZERO_B4(z)->input.cmdDownForward2.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward2.step++;
      }
      break;
    }
    case DOWN_FORWARD2_STEP_MIDDLE:
    case DOWN_FORWARD2_STEP_MIDDLE_2: {
      // 時間内に ↓ か → か ← (斜めでもよい)
      if (ZERO_B4(z)->input.cmdDownForward2.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        ZERO_B4(z)->input.cmdDownForward2.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward2.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdDownForward2.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward2.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdDownForward2.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward2.step++;
      }
      break;
    }
    case DOWN_FORWARD2_STEP_FORWARD:
    case DOWN_FORWARD2_STEP_FORWARD_2: {
      // 時間内に → か ← (↓ を含まない), その向きを覚える
      if (ZERO_B4(z)->input.cmdDownForward2.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdDownForward2.isDirRight = TRUE;
        ZERO_B4(z)->input.cmdDownForward2.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward2.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdDownForward2.isDirRight = FALSE;
        ZERO_B4(z)->input.cmdDownForward2.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdDownForward2.step++;
      }
      break;
    }
    case DOWN_FORWARD2_STEP_DONE: {
      // 成立してから COMMAND_FRAMES の間 TRUE を返す
      if (ZERO_B4(z)->input.cmdDownForward2.timer-- == 0) {
        ZERO_B4(z)->input.cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;
        return FALSE;
      }
      return TRUE;
    }
    default: {
      ZERO_B4(z)->input.cmdDownForward2.step = DOWN_FORWARD2_STEP_DOWN;
      break;
    }
  }
  return FALSE;
}

// アルティメットモードの →↑ のコマンド入力を 1 フレーム分進め, 成立していれば TRUE を返す
static bool32 Zero_UpdateCommandForwardUp(Player* z) {
  switch (ZERO_B4(z)->input.cmdForwardUp.step) {
    case COMMAND_STEP_FIRST: {
      // → か ← (↑ を含まない)
      if (ZERO_B4(z)->input.raw & DPAD_UP) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdForwardUp.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardUp.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdForwardUp.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardUp.step++;
      }
      break;
    }
    case COMMAND_STEP_MIDDLE: {
      // 時間内に ↑ か → か ← (斜めでもよい)
      if (ZERO_B4(z)->input.cmdForwardUp.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardUp.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & DPAD_UP) {
        ZERO_B4(z)->input.cmdForwardUp.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardUp.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdForwardUp.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardUp.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdForwardUp.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardUp.step++;
      }
      break;
    }
    case COMMAND_STEP_LAST: {
      // 時間内に ↑ だけ (左右を含まない)
      if (ZERO_B4(z)->input.cmdForwardUp.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardUp.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & (DPAD_RIGHT | DPAD_LEFT)) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_UP) {
        ZERO_B4(z)->input.cmdForwardUp.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardUp.step++;
      }
      break;
    }
    case COMMAND_STEP_DONE: {
      // 成立してから COMMAND_FRAMES の間 TRUE を返す
      if (ZERO_B4(z)->input.cmdForwardUp.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardUp.step = COMMAND_STEP_FIRST;
        return FALSE;
      }
      return TRUE;
    }
    default: {
      ZERO_B4(z)->input.cmdForwardUp.step = COMMAND_STEP_FIRST;
      break;
    }
  }
  return FALSE;
}

// アルティメットモードの →↓ のコマンド入力を 1 フレーム分進め, 成立していれば TRUE を返す
static bool32 Zero_UpdateCommandForwardDown(Player* z) {
  switch (ZERO_B4(z)->input.cmdForwardDown.step) {
    case COMMAND_STEP_FIRST: {
      // → か ← (↓ を含まない)
      if (ZERO_B4(z)->input.cmdForwardDown.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardDown.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdForwardDown.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardDown.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdForwardDown.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardDown.step++;
      }
      break;
    }
    case COMMAND_STEP_MIDDLE: {
      // 時間内に ↓ か → か ← (斜めでもよい), 左右のときはその向きを覚える
      if (ZERO_B4(z)->input.cmdForwardDown.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardDown.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        ZERO_B4(z)->input.cmdForwardDown.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardDown.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_RIGHT) {
        ZERO_B4(z)->input.cmdForwardDown.isDirRight = TRUE;
        ZERO_B4(z)->input.cmdForwardDown.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardDown.step++;
      } else if (ZERO_B4(z)->input.raw & DPAD_LEFT) {
        ZERO_B4(z)->input.cmdForwardDown.isDirRight = FALSE;
        ZERO_B4(z)->input.cmdForwardDown.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardDown.step++;
      }
      break;
    }
    case COMMAND_STEP_LAST: {
      // 時間内に ↓ だけ (左右を含まない)
      if (ZERO_B4(z)->input.cmdForwardDown.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardDown.step = COMMAND_STEP_FIRST;
      }
      if (ZERO_B4(z)->input.raw & (DPAD_RIGHT | DPAD_LEFT)) {
        break;
      }
      if (ZERO_B4(z)->input.raw & DPAD_DOWN) {
        ZERO_B4(z)->input.cmdForwardDown.timer = COMMAND_FRAMES;
        ZERO_B4(z)->input.cmdForwardDown.step++;
      }
      break;
    }
    case COMMAND_STEP_DONE: {
      // 成立してから COMMAND_FRAMES の間 TRUE を返す
      if (ZERO_B4(z)->input.cmdForwardDown.timer-- == 0) {
        ZERO_B4(z)->input.cmdForwardDown.step = COMMAND_STEP_FIRST;
        return FALSE;
      }
      return TRUE;
    }
    default: {
      ZERO_B4(z)->input.cmdForwardDown.step = COMMAND_STEP_FIRST;
      break;
    }
  }
  return FALSE;
}
