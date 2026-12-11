#ifndef __INCLUDE_PLAYER_H__
#define __INCLUDE_PLAYER_H__

#include "entity.h"
#include "entity_macros.h"
#include "gba/gba.h"
#include "hitbox.h"
#include "input.h"
#include "player/input.h"
#include "player_id.h"
#include "player_status.h"
#include "types.h"

// Zero_b4.chargeSaber, チャージセイバーによる攻撃中にセットされる(攻撃終わったらクリア)
typedef enum {
  CHARGE_SABER_GROUND = 1,  // 地上チャージセイバー
  CHARGE_SABER_AIR = 2,     // 空中チャージセイバー
  CHARGE_SABER_WALL = 3,    // 壁チャージセイバー
  CHARGE_SABER_LADDER = 4,  // ハシゴチャージセイバー
} ChargeSaberKind;

// Zero_b4.attackState8[0], 攻撃の段階, 各モードの攻撃ルーチン (Zero_UpdateWallAttack など) の表の添字
typedef enum {
  ATTACK_STATE_INIT = 0,       // 攻撃していない, 次のフレームで READY に進んで攻撃の入力を見始める
  ATTACK_STATE_READY = 1,      // 攻撃できるようになるのを毎フレーム調べて待つ
  ATTACK_STATE_NOP = 2,        // 何もしない, どこからも設定されない
  ATTACK_STATE_ATTACKING = 3,  // 武器ごとの攻撃中
} ZeroAttackState;

// Zero_b4.attackState8[1], 武器ごとの攻撃の段階, 意味は武器とモードで変わる (下の enum), どの武器でも 0 が最初の段階
#define ATTACK_STEP_START 0

// バスターの attackState8[1], どのモードでも同じ
typedef enum {
  BUSTER_SHOOT = 0,     // 弾を出して撃つモーションを始める
  BUSTER_MOTION_1 = 1,  // 撃つモーションの 1 コマ目
  BUSTER_MOTION_2 = 2,  // 撃つモーションの 2 コマ目
  BUSTER_COOLDOWN = 3,  // 撃った後の硬直
} ZeroBusterStep;

// シールドの attackState8[1], どのモードでも同じ
typedef enum {
  SHIELD_INPUT = 0,    // 入力を見て使い方を決める
  SHIELD_GUARD = 1,    // 構える
  SHIELD_UNGUARD = 2,  // 構えを解く
  SHIELD_THROW = 3,    // チャージしたシールドを投げる
  SHIELD_SWEEP = 4,    // クロールシールド
  SHIELD_ORBIT = 5,    // サーキュラシールド
} ZeroShieldStep;

// ロッドの attackState8[1], どのモードでも並びは同じで, 空中, 壁, はしごでは使わない段階がある (空中の 2, 4, 6 は振り終わり)
typedef enum {
  ROD_INPUT = 0,              // 入力を見て振り方を決める
  ROD_HORIZONTAL_0 = 1,       // 前に突く
  ROD_HORIZONTAL_1 = 2,       // 前に突く (続けて振ったときの 2 振り目)
  ROD_UP_0 = 3,               // 上に突く
  ROD_UP_1 = 4,               // 上に突く (2 振り目)
  ROD_DOWN_0 = 5,             // 下に突く
  ROD_DOWN_1 = 6,             // 下に突く (2 振り目)
  ROD_CHARGE_HORIZONTAL = 7,  // チャージしたロッドを前に突く
  ROD_CHARGE_UP = 8,          // チャージしたロッドを上に突く
  ROD_CHARGE_DOWN = 9,        // チャージしたロッドを下に突く
  ROD_RECOIL_JUMP = 10,       // 下に突いてリコイルジャンプした後 (地上では何もしない)
  ROD_THOUSAND_SLASH = 11,    // 千裂斬, 地上だけ
} ZeroRodStep;

// 地上で立っているときのセイバーの attackState8[1], 歩きとダッシュからチャージ斬りへ移るときもこれを使う
typedef enum {
  IDLE_SABER_INPUT = 0,          // 入力を見て技を決める
  IDLE_SABER_TRIPLE_1 = 1,       // 三段斬りの 1 段目
  IDLE_SABER_TRIPLE_2 = 2,       // 三段斬りの 2 段目
  IDLE_SABER_TRIPLE_3 = 3,       // 三段斬りの 3 段目
  IDLE_SABER_CHARGE = 4,         // チャージ斬り
  IDLE_SABER_SLASH_UP = 5,       // 斬り上げ
  IDLE_SABER_THROW_BLADE = 6,    // 斬影弾
  IDLE_SABER_SPLIT_HEAVENS = 7,  // 龍炎刃の構え
  IDLE_SABER_SMASH = 8,          // 落砕牙で着地した後の斬り
} ZeroIdleSaberStep;

// 歩いているときのセイバーの attackState8[1] (名前は仮)
typedef enum {
  WALK_SABER_INPUT = 0,  // 入力を見る, チャージしていれば立ち止まってチャージ斬り
  WALK_SABER_1 = 1,      // 歩きながら斬る 1 段目
  WALK_SABER_2 = 2,      // 歩きながら斬る 2 段目
} ZeroWalkSaberStep;

// ダッシュしているときのセイバーの attackState8[1]
typedef enum {
  DASH_SABER_INPUT = 0,    // 入力を見て技を決める
  DASH_SABER_SLASH = 1,    // ダッシュ斬り
  DASH_SABER_GALE = 2,     // 烈風撃
  DASH_SABER_ROLLING = 3,  // マルサスの回転斬り
} ZeroDashSaberStep;

// 空中のセイバーの attackState8[1], 地上の龍炎刃から跳び上がるときもこれを使う
typedef enum {
  AIR_SABER_INPUT = 0,          // 入力を見て技を決める
  AIR_SABER_SLASH = 1,          // 空中斬り
  AIR_SABER_HOLD = 2,           // 斬り終わりの姿勢を保つ
  AIR_SABER_END = 3,            // 斬り終わり
  AIR_SABER_CHARGE = 4,         // 空中のチャージ斬り
  AIR_SABER_SPLIT_HEAVENS = 5,  // 龍炎刃で跳び上がりながら斬る
  AIR_SABER_ROLLING = 6,        // 回転斬り
  AIR_SABER_SMASH = 7,          // 落砕牙
} ZeroAirSaberStep;

// 壁のセイバーの attackState8[1]
typedef enum {
  WALL_SABER_INPUT = 0,   // 入力を見て技を決める
  WALL_SABER_SLASH = 1,   // 壁斬り
  WALL_SABER_CHARGE = 2,  // 壁のチャージ斬り
} ZeroWallSaberStep;

// はしごのセイバーの attackState8[1]
typedef enum {
  LADDER_SABER_INPUT = 0,   // 入力を見て技を決める
  LADDER_SABER_SLASH = 1,   // はしご斬り
  LADDER_SABER_CHARGE = 2,  // はしごのチャージ斬り
} ZeroLadderSaberStep;

// Zero_b4.rodID, リコイルロッドの振り方, rod.c の表の添字
typedef enum {
  ROD_ID_IDLE_HORIZONTAL_0 = 0,
  ROD_ID_IDLE_HORIZONTAL_1 = 1,  // 続けて振ったときの 2 振り目
  ROD_ID_IDLE_UP_0 = 2,
  ROD_ID_IDLE_UP_1 = 3,
  ROD_ID_IDLE_DOWN_0 = 4,
  ROD_ID_IDLE_DOWN_1 = 5,
  ROD_ID_AIR_HORIZONTAL = 6,
  ROD_ID_AIR_UP = 7,
  ROD_ID_AIR_DOWN = 8,
  ROD_ID_WALL = 9,
  ROD_ID_LADDER = 10,
  ROD_ID_IDLE_CHARGE_HORIZONTAL = 11,
  ROD_ID_IDLE_CHARGE_UP = 12,
  ROD_ID_IDLE_CHARGE_DOWN = 13,
  ROD_ID_AIR_CHARGE_HORIZONTAL = 14,
  ROD_ID_AIR_CHARGE_UP = 15,
  ROD_ID_AIR_CHARGE_DOWN = 16,
  ROD_ID_WALL_CHARGE = 17,
  ROD_ID_LADDER_CHARGE = 18,
  ROD_ID_RECOIL_JUMP = 19,      // 地上で下に突いて跳び上がっている間 (名前は仮)
  ROD_ID_AIR_RECOIL_JUMP = 20,  // 空中で下に突いて跳び上がっている間 (名前は仮)
  ROD_ID_THOUSAND_SLASH = 21,   // 千裂斬
  ROD_ID_NONE = 0xFF,           // 振っていない
} ZeroRodID;

// Zero_b4.shieldGuardID, シールドを構えたときの姿勢, CreateWeaponShieldGuard の n
typedef enum {
  SHIELD_GUARD_IDLE = 0,
  SHIELD_GUARD_WALK = 1,
  SHIELD_GUARD_AIR = 2,
  SHIELD_GUARD_WALL = 3,
  SHIELD_GUARD_LADDER = 4,
  SHIELD_GUARD_NONE = 0xFF,  // 構えていない
} ZeroShieldGuardID;

// Zero_b4.shieldThrowID, シールドを投げたときの姿勢
typedef enum {
  SHIELD_THROW_IDLE = 0,
  SHIELD_THROW_AIR = 1,
  SHIELD_THROW_WALL = 2,
  SHIELD_THROW_LADDER = 3,
  SHIELD_THROW_NONE = 0xFF,  // 投げていない
} ZeroShieldThrowID;

// Zero_b4.recoilJumpState, リコイルジャンプの状態
typedef enum {
  RECOIL_JUMP_NONE = 0,
  RECOIL_JUMP_HIT = 1,          // 下向きのチャージロッドが地形や敵に当たった
  RECOIL_JUMP_FROM_GROUND = 2,  // 地上から跳ぶ
  RECOIL_JUMP_FROM_AIR = 3,     // 空中から跳ぶ
} ZeroRecoilJumpState;

// Zero_b4.unequippedWeapons の bit7, メニューを閉じたフレームの印 (bit0..3 は 1 << WeaponIDu8)
#define UNEQUIPPED_MENU_CLOSED (1 << 7)

// Zero_b4.bodyShape, 判定に使う体の形, 地形との判定 (collision) の箱 gZeroTerrainBoxes と hitbox の定義 gZeroHitboxDefs の添字
typedef enum {
  BODY_SHAPE_STAND = 0,  // 通常の立ち姿, Zero_Update が毎フレーム最初にこれに戻すので歩きやジャンプもこれ
  BODY_SHAPE_DASH = 1,
  BODY_SHAPE_WALL = 2,
  BODY_SHAPE_SHADOW = 3,
  BODY_SHAPE_DOOR_2D = 4,
  BODY_SHAPE_DOOR_3D = 5,
  BODY_SHAPE_COUNT,
} ZeroBodyShape;

// ゼロ専用の状態 (Player の 0xB4〜0x27B), ミニゲームの操作キャラはここを使わない
// PlayerState とかに名前変更予定
typedef struct Zero_b4 {
  PlayerStatus status;          // 0x00 (-> 0xB4)
  WeaponIDu8 mainCopy;          // 0x30 (-> 0xE4)
  WeaponIDu8 subCopy;           // 0x31 (-> 0xE5)
  u16 unk_e6;                   // 0x32 (-> 0xE6), padding?
  u8 prevMode;                  // 0x34 (-> 0xE8), 直前の Entity.mode[1]
  u8 prevPhase;                 // 0x35 (-> 0xE9), 直前の Entity.mode[2]
  State32 attackState;          // 0x38 (-> 0xEC), u8[4] だとアラインメントが4にならないので、 ただのu32 か union だと考えられる
  u8 unused_f0[4];              // 0x3C (-> 0xF0), 直近の attackState　を保存する場所だと思うけど使われてないっぽい
  Entity* shadow;               // 0x40 (-> 0xF4), afterimage on dash(ダッシュ時の残像)
  u8 wallDustTimer;             // 0x44 (-> 0xF8), 壁ずり中に毎フレーム減っていって0xFFになったら土煙
  s16 sound;                    // 0x46 (-> 0xFA)
  u8 unk_fc[4];                 // 0x48 (-> 0xFC), 不使用?
  Coords32 prevCoord;           // 0x4C (-> 0x100)
  s32 blownSpeed;               // 0x54 (-> 0x108), パンテオンフィストに吹っ飛ばされた時用(ジャンプ時のX速度にふっ飛ばしを加えるため)
  s32 deltaX;                   // 0x58 (-> 0x10C), 前のフレームからゼロがどれだけX方向に移動したか
  u8 dashTimer;                 // 0x5C (-> 0x110)
  u8 wallJumpLock;              // 0x5D (-> 0x111), 壁を蹴ると 7 にして毎フレーム減らす, 0 でない間は左右の入力を受け付けず蹴った勢いのまま進む
  u8 dashJumpGrace;             // 0x5E (-> 0x112), 普通のジャンプとロッドのジャンプで踏み切ると 4 にして毎フレーム減らす, 0 でない間にダッシュを押すとダッシュジャンプになる
  bool8 softPlatform;           // 0x5F (-> 0x113), すり抜け床をすり抜け中か(すり抜け中=すり抜け床と重なっているか)
  u32 softPlatformY;            // 0x60 (-> 0x114), 下ボタンですり抜け床をすり抜けた際の すり抜け床 のY座標 (すり抜け中かのチェックで利用), 符号なしで比べる
  bool8 attackedFromRight;      // 0x64 (-> 0x118), 攻撃してきた相手がゼロより右にいるか (相手がいなければゼロの向き), のけぞる向きと押し戻す向きを決める
  bool8 isAreaChange;           // 0x65 (-> 0x119), 横方向のエリア移動(ドアとか)中に立ってる
  bool8 airJumped;              // 0x66 (-> 0x11A), ゼロが空中ジャンプをしたかどうか
  bool8 ripple;                 // 0x67 (-> 0x11B), 海面を行き来している最中にTRUE(水飛沫をゼロが出している)
  bool8 canSplashJump;          // 0x68 (-> 0x11C), 水面に近いときにセットされる
  u8 slowdown;                  // 0x69 (-> 0x11D), 動きを遅くする量 (256 分率, 速度は (0x100 - slowdown) / 0x100 倍), くっついた雪玉などが足し, 外れるときに同じ量を引く
  u8 idleFrame;                 // 0x6A (-> 0x11E), For auto recover
  bool8 slip;                   // 0x6B (-> 0x11F), 1にするとゼロが滑る
  u8 floatTimer;                // 0x6C (-> 0x120), Timer for Birleaf(or Biraid) floating. バーリーフ(バーエイド)によって浮いていられる残り時間
  CyberElfID usingElf;          // 0x6D (-> 0x121), エルフメニューで使うと決めたエルフの ID, そのエルフが効果を出し終えると gElfFlags で使用済みにする
  bool8 blown;                  // 0x6E (-> 0x122), Is Zero blown away by Panthon Fist?
  u8 dashDustTimer;             // 0x6F (-> 0x123), ダッシュ時に3フレームごとに土煙を発生させるためのフレームカウンタ
  u8 cannotMove : 1;            // 0x70.0 (-> 0x124.0), 移動できない (セイバーの三段斬り中などに立つ, 地上のバスターは撃ちながら動けるので立たない)
  u8 cannotDash : 1;            // 0x70.1 (-> 0x124.1), ダッシュできない (シールドブーメランを構えている間)
  u8 cannotShield : 1;          // 0x70.2 (-> 0x124.2), シールドで防御できない?
  u8 restrictB3 : 1;            // 0x70.3 (-> 0x124.3)
  u8 mainAttacking : 1;         // 0x70.4 (-> 0x124.4), メインウェポン (status.weapons[0]) で攻撃している最中に立つ, Zero_IsShieldOK はこれが立っているとシールドを出させない
  u8 subAttacking : 1;          // 0x70.5 (-> 0x124.5), サブウェポンで攻撃している最中に立つ, mainAttacking のサブウェポン版
  u8 chargeSaberCarryOver : 1;  // 0x70.6 (-> 0x124.6), チャージ斬りの最中にモードが変わった印, 移った先のモードの攻撃はチャージ斬りの段階へ飛び, motionCmdIdx と motionDuration から続きを再生する
  u8 restrictB7 : 1;            // 0x70.7 (-> 0x124.7)
  u8 chargeSaber;               // 0x71 (-> 0x125), see ChargeSaberKind
  u8 rodID;                     // 0x72 (-> 0x126), リコイルロッドのアクションを区別するため
  u8 shieldThrowID;             // 0x73 (-> 0x127), シールドを投げたときの構え (0: 地上, 1: 空中, 2: 壁, 3: はしご), 投げ終わると 0xFF
  u8 usingWeapon;               // 0x74 (-> 0x128), ゼロが現在攻撃中の場合、その武器を示す
  u8 atkCooltime;               // 0x75 (-> 0x129), 次の攻撃を出せるまでのフレーム数 (短くするほどバスターの連射速度が上がる)
  u8 tripleSlashCounter;        // 0x76 (-> 0x12A), 三段切りで何段目かを記録しておく(コータスの衝撃波やﾋｯﾌｯﾊﾃﾞｲﾔｰとかで利用)
  u8 forceWeapon;               // 0x77 (-> 0x12B), 武器を装備していなくてもその武器の攻撃を強制する FFで何もしない
  u8 bulletCount;               // 0x78 (-> 0x12C), バスターを今どれだけ連射したか
  u8 saberAction;               // 0x79 (-> 0x12D), Weapon の work[0] の値と saberAction が一致しないとダメ
  u8 shieldGuardID;             // 0x7A (-> 0x12E), シールドの構え (0: 地上, 1: 歩き, 2: 空中, 3: 壁, 4: はしご), 構えていなければ 0xFF
  u8 unk_12f[2];                // 0x7B (-> 0x12F), padding?
  u8 mainChargeFrame;           // 0x7D (-> 0x131), メインウェポンをチャージしているフレーム
  u8 subChargeFrame;            // 0x7E (-> 0x132)
  u8 rodBufferedInputs;         // 0x7F (-> 0x133), ロッドの振りの最中に受け付けた攻撃入力 (先行入力) の数, 通常は 1 で次の振りにつなげ, サウザンドスラッシュ (Zero_IdleThousandSlash) では 3 回以上たまると振りを繰り返す
  u8 splitHeavensWait;          // 0x80 (-> 0x134), テンレツジンの発生8フレームを待つためのフレームカウンタ
  u8 recoilJumpState;           // 0x81 (-> 0x135), リコイルジャンプの状態 (see ZeroRecoilJumpState)
  u8 unequippedWeapons;         // 0x82 (-> 0x136), メニューで装備から外した武器のビット (1 << WeaponIDu8), bit7 はメニューを閉じたフレームの印, 次のフレームまで残り, 各武器の MenuExit が自分の弾を消すのに使う
  u8 rodHitBurstSerial;         // 0x83 (-> 0x137), RodHitBurst を出すたびに増やす通し番号, 古いものはこれと自分の番号が違うと消える
  s16 recoilJumpDx;             // 0x84 (-> 0x138), リコイルジャンプのX速度を記録しておく
  u8 saberSmashElecCount;       // 0x86 (-> 0x13A), ラクサイガで出る電気玉の現在の個数をカウントしている(その他の用途はない?)
  u8 rodToggle;                 // 0x87 (-> 0x13B), リコイルロッドで通常攻撃を連続で打つ場合に、奇数発目の振り向きモーションを管理するためのToggle (0x00 or 0x10)
  u8 unk_13c[2];                // 0x88 (-> 0x13C), padding?
  MotionID prevMotion;          // 0x8A (-> 0x13E), これ以降 スプライトアニメーション関連
  u8 motionCmdIdx;              // 0x8C (-> 0x140)
  u8 motionDuration;            // 0x8D (-> 0x141)
  bool8 animDisabled;           // 0x8E (-> 0x142), ゼロの見た目が固定される
  u8 struggleRequest : 4;       // 0x8F.0 (-> 0x143.0), 拘束技 (ロコモイフやブリザックの吹雪など) が立てる, 0 でなければ拘束中のモーションを指定し直す (ゼロ側が読んだら 0 に戻す)
  u8 struggleMotion : 4;        // 0x8F.4 (-> 0x143.4), struggleRequest のときのモーション, 0 なら CM050_ZERO_STUN, それ以外なら CM049_ZERO_STUN
  u8 unk_144[3];                // 0x90 (-> 0x144), ?
  u8 bodyShape;                 // 0x93 (-> 0x147), see ZeroBodyShape
  u8 prevBodyShape;             // 0x94 (-> 0x148), 前のフレームの bodyShape
  bool8 damagedThisFrame;       // 0x95 (-> 0x149), このフレームでダメージを受けたか, 無敵中でもトゲで死ぬ
  Range boundsX;                // 0x98 (-> 0x14C), ゼロが動ける横の範囲 (左端と右端), 外に出ると押し戻される
  Range boundsY;                // 0xA0 (-> 0x154), 縦の範囲 (上端と下端)
  u8 colliders[16];             // 0xA8 (-> 0x15C), ゼロと干渉するHazardのidx(World.colliders.dataのidx)が入る
  u16 colliderIDs[16];          // 0xB8 (-> 0x16C), ゼロと干渉するHazardのEntityIDが入る
  u8 colliderCount;             // 0xD8 (-> 0x18C), .colliders の長さ
  bool8 onGround;               // 0xD9 (-> 0x18D), 地上にいる間 (のけぞりと拘束も含む) だけ立つ
  bool8 antlion;                // 0xDA (-> 0x18E)
  bool8 pushedOut;              // 0xDB (-> 0x18F), 壁にめり込んで押し出されたときにTRUE
  s32 horizontalSlide;          // 0xDC (-> 0x190), 0 でなければ毎フレームその分だけ横に押される (ブリザックのブリザードの風など), 正で右へ
  PlayerInputState input;       // 0xE0 (-> 0x194)
  bool8 globbed;                // 0x17C (-> 0x230), ビーサーバーのはちみつを食らっている状態
  bool8 inCyberSpace;           // 0x17D (-> 0x231)
  u8 elfMotion;                 // 0x17E (-> 0x232), ゼロの周りを飛ぶサイバーエルフの動き
  u8 subtankFilledFrame;        // 0x17F (-> 0x233), 毎フレーム減っていき、0になるとサブタンクが満タンになった音がなる
  u8 quicksandTimer;            // 0x180 (-> 0x234), 流砂から押し出されたときと夕闇の砂漠で流砂が動いているときに 16 にして毎フレーム減らす, 0 でない間はジャンプ中なども流砂から押し出し続ける
  s32 door3d_x;                 // 0x184 (-> 0x238), 3D ドアでゼロを歩かせる先の x 座標, 歩かせる Zero_WalkToDoor3D は mode[2] == 1 のときだけ呼ばれるが, Zero_StartDoor3D は mode[2] = 2 にするので使われていない可能性がある
  u8 unk_23c[64];               // 0x188 (-> 0x23C), 不使用
} Zero_b4;
static_assert(sizeof(Zero_b4) == 456);

#define attackState8 attackState.u8

typedef union MinigamePlayerState {
  u8 raw[16];  // 0x27C
  // 通常のプレイ中もバスターがここを使う
  struct {
    u8 unk_27c[14];  // 0x27C
    u8 laserAngle;   // 0x28A, リフレクトレーザーの最初の角度 (8bit 角度), 撃った向きと ↑ 入力で決まる
    u8 unk_28b;      // 0x28B
  } buster;
  struct {
    u8 chargeTime;         // 0x27C, B ボタンを押し続けているフレーム数 (200 で止まる), 10 でチャージの光を出す
    bool8 charged;         // 0x27D, チャージが溜まったか (chargeTime が 40 を超えた), 離すとチャージ攻撃になる
    u16 unk_27e;           // 0x27E
    u8 unk_280[4];         // 0x280
    u8 unk_284;            // 0x284
    u8 unk_285;            // 0x285
    u8 unk_286;            // 0x286
    u8 attackMotion;       // 0x287, 攻撃に使う sZeroMiniMotions の添字, 上下の入力とチャージで決まる
    u16 chargeSoundTimer;  // 0x288, 立っている間のフレーム数, 20 フレームごとにチャージ音を鳴らすのに使う
    u8 unk_28a[2];         // 0x28A
  } zero;
  struct {
    u8 element;                                  // 0x27C, 現在のXの属性(0: 炎 1: 雷, 2: 氷)
    u8 life;                                     // 0x27D, 残機 = あと何回ミスできるか
    u8 unk_27e;                                  // 0x27E
    u8 unk_27f;                                  // 0x27F
    struct MinigameVFXElement* elementIcons[3];  // 0x280, 左上の属性アイコン (CreateMinigameVFXElement), [0] が雷, [1] が炎, [2] が氷
  } copyx;
  struct {
    s32 homeX;       // 0x27C, スクロール位置から見たいつもの x, 押し戻されてもここへ戻っていく
    Enemy* falcon;   // 0x280, 乗っているアステファルコン (CreateHarpuiaMinigameAztecFalcon), 毎フレームハルピュイアの位置に合わせる
    bool8 airborne;  // 0x284, 空中にいるか, アステファルコンのアニメーションを切り替えるのに使う
    bool8 rising;    // 0x285, A ボタンでジャンプして上がっている最中か, A ボタンを離すと上がるのをやめる
    u8 unk_a;        // 0x286, 着地できない穴へ落ち始めると 120 にする, 読む所は見つかっていない
    u8 exitTimer;    // 0x287, 攻撃を受けると 90 にする, 残機が尽きた後はこれが 1 になったときに当たり判定を消す
    s32 groundY;     // 0x288, 着地できる一番低い y (始めの床の高さ), これより低い床へ落ちたら 0x7FFFFFFF にして, もう着地させない
  } harpuia;
  struct {
    s32 x;         // 0x27C
    u8 unk_4[12];  // 0x280
  } leviathan;
} MinigamePlayerState;
static_assert(sizeof(MinigamePlayerState) == 16);

// 0x02037C60
// プレイヤー(ゼロ、ミニゲームの操作キャラ)
struct Player {
  HITBOX_ENTITY_HDR;  // 0x00
  union {
    Zero_b4 zero;
  } unk_b4;                // 0xB4 (addr = 0x2037d14), 0x27B まで
  MinigamePlayerState mg;  // 0x27C, ほぼミニゲーム用だが通常時もバスターが一部を使う (buster)
};  // 652 bytes
static_assert(sizeof(Player) == 652);

typedef void (*PlayerFunc)(Player*);
typedef bool32 (*PlayerBoolFunc)(Player*);

// ゼロ固有の状態 (Player.unk_b4.zero) を指す, 名前が決まるまでの仮の名前
#define ZERO_B4(z) (&(z)->unk_b4.zero)
// ZERO_B4 の直接の形, ZERO_B4D(z).onGround のように . で触る, ポインタを経由する ZERO_B4 とは生成されるコードが変わる
#define ZERO_B4D(z) ((z)->unk_b4.zero)

typedef PlayerFunc PlayerRoutine[5];
extern const PlayerRoutine* const gPlayerFnTable[PLAYER_ENTITY_COUNT];

#define INIT_PLAYER_ROUTINE(entity, entityID) INIT_ENTITY_ROUTINE(gPlayerFnTable, entity, entityID)
#define SET_PLAYER_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gPlayerFnTable, entity, modeID)

#define BODY(z) ((ZERO_B4(z)->status).body)
#define FOOT(z) (ZERO_B4(z)->status.foot)
#define SATELITES(z, idx) ((ZERO_B4(z)->status).satelites[idx])

extern EntityHeader* gZeroHeaderPtr;
extern Player gPlayers[1];
extern Player* pZero2;

void InitPlayerHeader(EntityHeader* h, Player* p, s16 len);
Entity* Player_Alloc(void);
Entity* Player_AllocForScript(void);
void RemovePlayer(Entity* p);

void Player_LoadZeroPalette(Entity* _, u32 color);
void Player_LoadShadowDashPalette(Player* _, u32 color);
bool8 Player_UseSubtank(Player* z);
bool8 Player_IsMaxHPDoubled(Player* z);
u8 Player_GetMaxHP(Player* z);
u8 Player_GetBaseMaxHP(Player* z);
bool8 Player_AddECrystal(Player* z, u16 amount);
bool8 Player_FillSubtank(Player* z);
u8 Player_AddSlowdown(Player* z, u8 val);
u8 Player_RemoveSlowdown(Player* z, u8 val);
u8 Player_CountButtonMashing(Player* z);
void Player_ResetInput(Player* z);
void Player_ResetSatelliteElfPosition(Player* z);
u16 Player_GetDefaultMotion(Player* z);

#endif  // __INCLUDE_PLAYER_H__
