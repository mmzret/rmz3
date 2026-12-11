#ifndef __INCLUDE_BOSS_COPY_X_H__
#define __INCLUDE_BOSS_COPY_X_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

struct CircleWindow;

typedef struct BossCopyX {
  HITBOX_ENTITY_HDR;              // 0x00
  s32 leftWallX;                  // 0xB4
  s32 ceilingY;                   // 0xB8
  Coords32 prevCoord;             // 0xBC
  bool8 attackedFromRight;        // 0xC4, ひるんだときゼロが右にいたか, 書くだけで読まれない
  u8 element;                     // 0xC5, ショットの属性 (ノーマル, ファイア, エレキ, アイス)
  bool8 charged;                  // 0xC6, チャージ済み, 次のショットがチャージショットになる
  u8 unk_c7;                      // 0xC7, 地上のショットではチャージショットを撃ったか, 空中のショットでは反動で動き出すまでの待ち
  s16 accelX;                     // 0xC8, スライディングとノヴァストライクの横の加減速
  u16 unk_ca;                     // 0xCA
  u8 unk_cc;                      // 0xCC
  u8 shotRepeats;                 // 0xCD, ショットを撃ち終えたあと続けてもう一度撃つ残り回数
  u8 exChargeHp;                  // 0xCE, 体力がこれを下回るとレイジングエクスチャージを使う, 1度使うと 0 になる
  u8 fireShotCount;               // 0xCF, 出ているファイアショットの数, 0 になったら音を止める
  u16 unk_d0;                     // 0xD0
  u16 unk_d2;                     // 0xD2
  s32 floorY;                     // 0xD4
  s16 modeChangeHp;               // 0xD8, 体力がこれを下回るとモードチェンジする, するたびに今の体力より 8 少なくする
  u8 unk_da[2];                   // 0xDA
  u8 elementPool;                 // 0xDC, 次のモードチェンジで選べる属性のビット, 使い切ったら今の属性以外で埋め直す
  s8 counterHp;                   // 0xDD, ひるみ中に体力がこれを下回ると反撃する, ひるんでいない間は今の体力より 16 少なく保つ
  bool8 counterStrike;            // 0xDE, ひるみ中に削られすぎたときの反撃のノヴァストライクか, 弾かれない当たり判定で突っ込む
  u8 unk_df;                      // 0xDF
  struct CircleWindow* whiteout;  // 0xE0, 爆発で画面を白く塗りつぶす円
} BossCopyX;
static_assert(sizeof(BossCopyX) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_COPY_X_H__
