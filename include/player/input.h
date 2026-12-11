#ifndef __INCLUDE_PLAYER_INPUT_H__
#define __INCLUDE_PLAYER_INPUT_H__

// プレイヤーの操作入力, キーコンフィグ, キーの割り当てを通したあとのビット (PAD_*), コマンド入力

#include "gba/gba.h"
#include "input_bits.h"
#include "types.h"

typedef struct KeyMap {
  InputBits jump;  // 0x00
  InputBits dash;  // 0x02
  InputBits main;  // 0x04
  InputBits sub;   // 0x06
} KeyMap;
static_assert(sizeof(KeyMap) == 8);

// KeyConfig.btnMode, ボタン設定
enum ButtonMode {
  BTN_MODE_TYPE_A = 0,  // メインウェポン: B, ジャンプ: A, ダッシュ: L, サブウェポン: R
  BTN_MODE_TYPE_B = 1,  // メインウェポン: B, ジャンプ: A, ダッシュ: R, サブウェポン: L
  BTN_MODE_CUSTOM = 2,  // KeyConfig.keys の割り当て
};

// KeyConfig.attackMode, アタックモード
enum AttackMode {
  ATTACK_MODE_TYPE_A = 0,  // メインのボタンでメインウェポン, サブのボタンを押しながらメインのボタンでサブウェポン (チャージは共有)
  ATTACK_MODE_TYPE_B = 1,  // メインのボタンでメインウェポン, サブのボタンでサブウェポン
  ATTACK_MODE_TYPE_C = 2,  // サブのボタンでメインのボタンの武器をメインとサブで切り替える
};

typedef struct KeyConfig {
  KeyMap keys;     // 0x00
  u8 btnMode;      // 0x08, ボタン設定 (enum ButtonMode)
  u8 attackMode;   // 0x09, アタックモード (enum AttackMode)
  u8 typeCWeapon;  // 0x0A, アタックモードがタイプC のときにメインのボタンで使う武器 (0: メインウェポン, 1: サブウェポン), サブのボタンで切り替える
  u8 _;            // 0x0B, padding
} KeyConfig;
static_assert(sizeof(KeyConfig) == 12);

// アルティメットモードのコマンド入力 (↓→ や →↓ など) の進み具合, 毎フレーム ultimate_command_* が更新する
typedef struct PACKED CommandInput {
  u8 timer;          // 0x00, 次の入力を待つ残りフレーム, 待ちきれないと step を 0 に戻す
  u8 step;           // 0x01, 何段目まで入力が進んだか (CommandStep, ↓→↓→ は CommandDownForward2Step), 最後の段まで進むとコマンド成立
  bool8 isDirRight;  // 0x02, 入力した向き (右なら TRUE), 成立したときゼロをこの向きに振り向かせる
} CommandInput;
static_assert(sizeof(CommandInput) == 3);

// ↓→, →↑, →↓ の CommandInput.step, 最初の向き, 間, 最後の向き の 3 段を入力すると成立する
// 間の段は 2 つの向きのどちらかが入っていれば進むので, 斜めを入れなくても成立する (ゼロ3 から斜め入力が要らなくなった)
enum CommandStep {
  COMMAND_STEP_FIRST,   // 最初の向き (↓→ なら ↓) を待つ
  COMMAND_STEP_MIDDLE,  // 2 つの向きのどちらか (斜めでもよい) を待つ
  COMMAND_STEP_LAST,    // 最後の向き (↓→ なら →) を待つ
  COMMAND_STEP_DONE,    // 成立, この段の間はコマンドが入っている
};

// ↓→↓→ (cmdDownForward2) の CommandInput.step, ↓→ の 3 段を 2 回くり返す
enum CommandDownForward2Step {
  DOWN_FORWARD2_STEP_DOWN,       // 1 回目の ↓ を待つ
  DOWN_FORWARD2_STEP_MIDDLE,     // 1 回目の ↓ か → (斜めでもよい) を待つ
  DOWN_FORWARD2_STEP_FORWARD,    // 1 回目の → を待つ
  DOWN_FORWARD2_STEP_DOWN_2,     // 2 回目の ↓ を待つ
  DOWN_FORWARD2_STEP_MIDDLE_2,   // 2 回目の ↓ か → (斜めでもよい) を待つ
  DOWN_FORWARD2_STEP_FORWARD_2,  // 2 回目の → を待つ
  DOWN_FORWARD2_STEP_DONE,       // 成立, この段の間はコマンドが入っている
};

// ゼロを操作するボタンの入力 (PlayerInputState.pad), キーコンフィグの割り当てを通したあとの, ジャンプやメイン武器などのビット
// PAD_X は押している間, PAD_X_NEW は押した瞬間 (そのフレームに OFF から ON になった) に立つ
// 十字キーの PAD_RIGHT..PAD_DOWN は GBA のキーの DPAD_RIGHT..DPAD_DOWN と同じビット, PAD_X_NEW はその 4 ビット上なので, キー入力をそのまま写せる
// ジャンプが押されたかは, どの GBA のボタンに割り当てられているかを気にせず PAD_JUMP を見ればよい
#define PAD_JUMP_NEW (1 << 0)   // ジャンプのボタンを押した
#define PAD_JUMP (1 << 1)       // ジャンプのボタンを押している
#define PAD_DASH_NEW (1 << 2)   // ダッシュのボタンを押した
#define PAD_DASH (1 << 3)       // ダッシュのボタンを押している
#define PAD_RIGHT (1 << 4)      // 十字キーの → を押している
#define PAD_LEFT (1 << 5)       // 十字キーの ← を押している
#define PAD_UP (1 << 6)         // 十字キーの ↑ を押している
#define PAD_DOWN (1 << 7)       // 十字キーの ↓ を押している
#define PAD_RIGHT_NEW (1 << 8)  // 十字キーの → を押した
#define PAD_LEFT_NEW (1 << 9)   // 十字キーの ← を押した
#define PAD_UP_NEW (1 << 10)    // 十字キーの ↑ を押した
#define PAD_DOWN_NEW (1 << 11)  // 十字キーの ↓ を押した
#define PAD_MAIN_NEW (1 << 12)  // メイン武器のボタンを押した
#define PAD_MAIN (1 << 13)      // メイン武器のボタンを押している
#define PAD_SUB_NEW (1 << 14)   // サブ武器のボタンを押した
#define PAD_SUB (1 << 15)       // サブ武器のボタンを押している

typedef struct {
  InputBits history[64];         // 0x00 (-> 0x194), 直近64フレームのキー入力 idx=0が最新
  InputBits pressed;             // 0x80 (-> 0x214), 新たにOFFからONになったボタン
  InputBits raw;                 // 0x82 (-> 0x216), 実際に押されたGBAのボタン MapDef.pressedKeys が入る
  PlayerInput pad;               // 0x84 (-> 0x218), キーコンフィグの割り当てを通したあとの入力 (PAD_*, e.g. PAD_JUMP_NEW)
  KeyMap map;                    // 0x88 (-> 0x21C)
  CommandInput cmdDownForward;   // 0x90 (-> 0x224), ↓→ (セミチャージバスター, チャージリコイルロッド (前), チャージブーメラン)
  CommandInput cmdDownForward2;  // 0x93 (-> 0x227), ↓→↓→ (フルチャージバスター)
  struct PACKED {
    u8 timer;                   // 0x00
    u8 step;                    // 0x01
  } cmdForwardUp;               // 0x96 (-> 0x22A), →↑ (チャージリコイルロッド (上)), 上向きなので向きは持たない
  CommandInput cmdForwardDown;  // 0x98 (-> 0x22C), →↓ (チャージセイバー, チャージリコイルロッド (下), サーキュラシールド)
  u8 commandDashTimer;          // 0x9B (-> 0x22F), コマンドダッシュ (十字キーの左右の 2 回押し) の残りフレーム, 0 でない間は左右を押していればダッシュを続ける
} PlayerInputState;             // 156 bytes
static_assert(sizeof(PlayerInputState) == 156);

#endif  // __INCLUDE_PLAYER_INPUT_H__
