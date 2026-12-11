#ifndef __INCLUDE_BOSS_TRETISTA_H__
#define __INCLUDE_BOSS_TRETISTA_H__

#include "boss.h"
#include "entity.h"
#include "gba/gba.h"

typedef struct Tretista {
  HITBOX_ENTITY_HDR;                // 0x00
  u8 unk_b4;                        // 0xB4
  s8 lastAttack;                    // 0xB5, 最後に選んだ攻撃 (mode[1]), まだ選んでいないときは -1
  s8 prevAttack;                    // 0xB6, その 1 つ前に選んだ攻撃, 同じ攻撃が 3 回続かないようにする
  bool8 hitByPipe;                  // 0xB7, 投げたパイプを跳ね返されて自分に当たった
  s32 bouncerBaseX;                 // 0xB8, 登場演出でヘルバウンサーが走り込む位置の基準 (最初の位置から左へ 112px)
  u8 unk_bc[4];                     // 0xBC
  Entity* laserClaw;                // 0xC0, レーザークロウで出した光の爪, 撃破演出では爆発を入れる
  struct TretistaProj* heldObject;  // 0xC4, 持ち上げて投げるコンテナかパイプ
  Entity* hellBouncers[2];          // 0xC8, 一緒に戦う 2 体のヘルバウンサー
  s32 leftWallX;                    // 0xD0, 戦う部屋の左の壁の x
  s32 floorY;                       // 0xD4, 戦う部屋の床の y
  u8 unk_d8;                        // 0xD8
  u8 unk_d9;                        // 0xD9
  u8 unk_da[2];                     // 0xDA
  s32 rightWallX;                   // 0xDC, 戦う部屋の右の壁の x
  u8 unk_e0;                        // 0xE0
  u8 interruptedMode;               // 0xE1, リコイルロッドでのけぞる前の mode[1], ヘルバウンサーズの途中だったら立ち直ったあと続きに戻る
  u8 hellBouncersPhase;             // 0xE2, ヘルバウンサーズの mode[2] の写し
  u8 unk_e3;                        // 0xE3
} Tretista;
static_assert(sizeof(Tretista) == sizeof(Boss));

#endif  // __INCLUDE_BOSS_TRETISTA_H__
