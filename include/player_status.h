#ifndef __INCLUDE_PLAYER_STATUS_H__
#define __INCLUDE_PLAYER_STATUS_H__

#include "gba/gba.h"
#include "player/input.h"
#include "types.h"

// PlayerStatus.head の値
enum HeadChip {
  HEAD_CHIP_NONE = 0,         // ノーマルヘッド (チップなし)
  HEAD_CHIP_AUTORECOVER = 1,  // オートリカバリー, 立ち止まっていると HP が少しずつ回復する
  HEAD_CHIP_AUTOCHARGE = 2,   // オートチャージ, 自動でチャージされる
  HEAD_CHIP_QKCHARGE = 3,     // クイックチャージ, チャージに必要な時間が短くなる (シールドブーメランは対象外)
};

// PlayerStatus.body の値 (プレイヤーのカラーでもある)
enum BodyChip {
  BODY_CHIP_NONE = 0,      // ノーマルボディ (チップなし)
  BODY_CHIP_LIGHT = 1,     // ライト, 崩れる床や流砂, ゴミの上で沈まない, 突き攻撃を受けると吹き飛ぶ
  BODY_CHIP_ABSORBER = 2,  // アブゾーバ, ダメージを受けてものけぞらない
  BODY_CHIP_THUNDER = 3,   // サンダー, チャージ攻撃と一部の EX スキルに雷属性が付く
  BODY_CHIP_FLAME = 4,     // フレイム, チャージ攻撃と一部の EX スキルに炎属性が付く
  BODY_CHIP_ICE = 5,       // アイス, チャージ攻撃と一部の EX スキルに氷属性が付く
  BODY_CHIP_PROTO = 6,     // GAMEMODE_HARD 専用
  BODY_CHIP_ULTIMA = 7,    // GAMEMODE_ULTIMATE 専用
  BODY_CHIP_OMEGA = 8,
};

// PlayerStatus.foot の値
enum FootChip {
  FOOT_CHIP_NONE = 0,    // ノーマルフット (チップなし)
  FOOT_CHIP_SPLASH = 1,  // スプラッシュジャンプ, 水面をジャンプできる
  FOOT_CHIP_DOUBLE = 2,  // ダブルジャンプ, 2 段ジャンプができる
  FOOT_CHIP_SHADOW = 3,  // シャドウダッシュ, ダッシュ中は敵と敵弾に当たらない (アイテムも取れない)
  FOOT_CHIP_QUICK = 4,   // クイック, 走る速度が上がる (ダッシュの速度は変わらない)
  FOOT_CHIP_SPIKE = 5,   // スパイク, 氷など滑る地面でも普通に移動できる
  FOOT_CHIP_FROG = 6,    // フロッグ, 壁からずり落ちる速度が遅くなる
  FOOT_CHIP_ULTIMA = 7,  // アルティメットフット, ほかのフットチップの能力が全部入る
};

// PlayerStatus.exSkill, unlockedExSkill のビット番号
#define EXSKILL_ID_LASER 0     // リフレクトレーザー, フルチャージバスターが壁で反射するレーザーになる (無属性)
#define EXSKILL_ID_VSHOT 1     // Vショット, 雷属性のとき, バスターの弾が V 字に 2 発ずつ飛ぶ
#define EXSKILL_ID_BURST 2     // バーストショット, フルチャージバスターが爆発する弾になる (炎属性)
#define EXSKILL_ID_BLIZZ 3     // ブリザードアロー, フルチャージバスターが氷の球と 3 本の矢になる (氷属性)
#define EXSKILL_ID_GALE 4      // レップウゲキ, ダッシュセイバーが多段ヒットのダッシュ突きになる (無属性)
#define EXSKILL_ID_SMASH 5     // ラクサイガ, 空中で↓+セイバーで降下攻撃, 雷属性なら着地で地を這う電撃が出る
#define EXSKILL_ID_SPLIT 6     // テンレツジン, 地上で↑+セイバーで対空斬り, 炎属性なら高く上がる
#define EXSKILL_ID_THROW 7     // ザンエイダン, 地上で↓+セイバーで衝撃波を飛ばす, 氷属性なら画面端まで届く
#define EXSKILL_ID_THOUSAND 8  // サウザンドスラッシュ, リコイルロッドを 3 回続けて入力すると連続突き (無属性)
#define EXSKILL_ID_SOUL 9      // ソウルランチャー, チャージリコイルを上に撃つと 4 つの弾が降る, 炎属性なら落ちた所に炎が残る
#define EXSKILL_ID_SWEEP 10    // クロールシールド, 投げたシールドが地形に沿って転がる, 雷属性なら軌跡に電撃が出る
#define EXSKILL_ID_ORBIT 11    // サーキュラシールド, ↓+シールド投げでシールドがゼロの周りを回る, 氷属性なら回転数が増える
#define EXSKILL_ID_NONE 255

#define STAT_HDR                                                        \
  u8 satelites[2]; /* 0x00, 装備しているサテライトエルフ */             \
  u16 unused;      /* 0x02 */                                           \
  u16 fusions;     /* 0x04, フュージョンエルフでどれだけ減点もらうか */ \
  u16 EC;          /* 0x06, E-Crystal, 所持金 */                        \
  u8 subtankHP[4]; /* 0x08 */

// PlayerStatus の先頭 (STAT_HDR) と同じ並び, サテライトエルフやサブタンクなどの強化要素と E クリスタル
// StageRun_Load が GameSaveData.status のこの部分を GameSaveData.playerAsset に取っておき, ゲームオーバーのとき (Play_GameOver) に GameSaveData.status へ書き戻す
typedef struct PlayerAsset {
  STAT_HDR;  // 0x00
} PlayerAsset;
static_assert(sizeof(PlayerAsset) == 12);

// ステージをまたいで持ち越すプレイヤーの状態, LoadZeroStatus / StoreZeroStatus がセーブデータ (GameSaveData.status) と Player の間でまるごと写す
typedef struct PlayerStatus {
  STAT_HDR;               // 0x00
  WeaponIDu8 weapons[2];  // 0x0C, 0: メイン武器, 1: サブ武器
  u8 element;             // 0x0E
  u8 head;                // 0x0F, 装備しているヘッドチップ (see HeadChip)
  u8 body;                // 0x10, 装備しているボディチップ (see BodyChip)
  u8 foot;                // 0x11, 装備しているフットチップ (see FootChip)
  u16 exSkill;            // 0x12
  u16 unlockedExSkill;    // 0x14
  u8 unlockedWeapon;      // 0x16
  u8 unlockedHead;        // 0x17, HeadChip のアンロック状況, (1 << n) が HeadChip n のアンロック状態
  u8 unlockedBody;        // 0x18, BodyChip のアンロック状況, (1 << n) が BodyChip n のアンロック状態
  u8 unlockedFoot;        // 0x19, FootChip のアンロック状況, (1 << n) が FootChip n のアンロック状態
  u8 playerGameMode;      // 0x1A, ゲームモード (GAMEMODE_NORMAL, GAMEMODE_HARD, GAMEMODE_ULTIMATE)
  KeyConfig keyConfig;    // 0x1C
  u8 charge[2];           // 0x28, 0: メイン武器, 1: サブ武器
  u16 unk_2a;             // 0x2A
  u8 maxHP;               // 0x2C
  u8 dying;               // 0x2D, ゼロが肩を抑えてハァハァしているか
  u16 pad_2e;             // 0x2E, padding
} PlayerStatus;
static_assert(sizeof(PlayerStatus) == 48);

#endif  // __INCLUDE_PLAYER_STATUS_H__
