#ifndef __INCLUDE_BOSS_BABY_ELF_H__
#define __INCLUDE_BOSS_BABY_ELF_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

// work[0] が 0 ならクリエ (体力ゲージを持つ方, link がプリエ), 1 ならプリエ (owner がクリエ)
typedef struct BabyElf {
  HITBOX_ENTITY_HDR;    // 0x00
  s32 centerX;          // 0xB4, 部屋の中央の x (から 8 ピクセル左)
  s32 roomBottom;       // 0xB8, 部屋の下端
  Coords32 home;        // 0xBC, 8 の字を描いて飛ぶときの中心
  u16 phase;            // 0xC4, 8 の字の位相
  u8 palAnim;           // 0xC6, 動かしているパレットアニメーションの ID, 0 なら無し
  u8 side;              // 0xC7, 0 なら部屋の左側, 1 なら右側にいる
  bool8 orbsDone;       // 0xC8, 立つとエルブズスパークで出した光の玉 (CreateBabyElfOrbs) が消える
  bool8 syncFlag;       // 0xC9, ループショットとシャイニングヴェールで相方に送る合図
  s16 savedHp;          // 0xCA, 合体したときの体力, ここから 16 以上減ると分かれる
  u8 prevMode;          // 0xCC, 前回選んだ技
  u8 repeatCount;       // 0xCD, prevMode を続けて選んだ回数
  bool8 loopDone;       // 0xCE, スインギングスパークルで部屋を 1 周して中央に戻った, 光の玉 (CreateBabyElfSparkleOrbs) が読む
  u8 burstCount;        // 0xCF, 出ているエルブズスパークの爆発 (CreateBabyElfBurst) の数
  u8 burstFlash;        // 0xD0, 1 なら爆発の間の画面のパレットアニメーションを動かしている
  bool8 sparseSparkle;  // 0xD1, 立っているとイベント中のキラキラ (CreateBabyElfSparkle) を出す間隔が 7 から 17 になる
  u8 unk_d2[18];        // 0xD2
} BabyElf;
static_assert(sizeof(BabyElf) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_BABY_ELF_H__
