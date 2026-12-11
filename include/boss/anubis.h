#ifndef __INCLUDE_BOSS_ANUBIS_H__
#define __INCLUDE_BOSS_ANUBIS_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

// Anubis.signals のビット
#define ANUBIS_OPEN_COFFIN (1 << 0)      // 登場時に乗ってきた棺を開ける
#define ANUBIS_THROW_ROD (1 << 1)        // 杖を投げる (Spinning Cane)
#define ANUBIS_CALL_ROD (1 << 2)         // 宙で回している杖を呼び戻す, 杖が手元に戻ると消える
#define ANUBIS_SPIN_ROD (1 << 3)         // 杖を地面に這わせて回す (EX 技 Spin Crawler)
#define ANUBIS_WAIT_ROD (1 << 4)         // 這わせた杖が戻るのを待っている, 杖が手元に戻ると消える
#define ANUBIS_IN_SAND (1 << 5)          // 砂に潜っている, 杖も一緒に潜る
#define ANUBIS_EMERGE (1 << 6)           // 砂から出てくる, 杖も一緒に出てくる
#define ANUBIS_RAISE_ROD (1 << 7)        // 杖を掲げて Pantheon Zombie を呼ぶ, 杖が掲げ終わると消える
#define ANUBIS_CRUMBLE_ZOMBIES (1 << 8)  // 出ている Pantheon Zombie を崩して消す

typedef struct Anubis {
  HITBOX_ENTITY_HDR;        // 0x00
  Entity* elfx;             // 0xB4
  Coords32 arena;           // 0xB8, ボス部屋の基準位置, x は部屋の横の中央, y は部屋の下端 (Anubis_Init で画面単位に揃えて決める)
  u32 signals;              // 0xC0, 杖, 棺, Pantheon Zombie への合図 (ANUBIS_*)
  s32 hoverY;               // 0xC4, 浮いて上下に揺れるときの中心の y
  u16 hoverPhase;           // 0xC8, 上下の揺れの位相
  u8 zeroHurtTimer;         // 0xCA, ゼロがダメージを受けると 96 にして毎フレーム減らす, 0 でないとき Pantheon Zombie は当たり判定を変える
  u8 pzombieCount;          // 0xCB
  bool8 attackedFromRight;  // 0xCC, 最後に右から攻撃を受けたか
  u8 sinkCheckHp;           // 0xCD, ここから HP が 16 以上減ると砂に潜るか砂の地形を変える
  u8 sandShape;             // 0xCE, 今の砂の地形, 0 で平ら
  u8 sandShiftCooldown;     // 0xCF, 0 でない間は砂の地形を変える技を選ばない
  s16 se;                   // 0xD0, 杖の回る音, 鳴らしていないときは -1
  bool8 isFirstAttack;      // 0xD2, 最初の攻撃は必ず杖を投げる
  u8 unk_d3[17];            // 0xD3
} Anubis;
static_assert(sizeof(Anubis) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_ANUBIS_H__
