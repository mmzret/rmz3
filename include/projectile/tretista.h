#ifndef __INCLUDE_PROJECTILE_TRETISTA_H__
#define __INCLUDE_PROJECTILE_TRETISTA_H__

#include "entity.h"
#include "gba/gba.h"
#include "projectile.h"

// TretistaProj.signals のビット, トレテスタ本体が持ち上げた物や出した物に送る合図
#define TRETISTA_PROJ_LANDED (1 << 0)      // 持ち上げたまま着地した
#define TRETISTA_PROJ_BEND_PIPE (1 << 1)   // パイプを曲げ始めた
#define TRETISTA_PROJ_THROW_PIPE (1 << 2)  // 曲げたパイプを投げる
#define TRETISTA_PROJ_THROW (1 << 3)       // コンテナを投げる
#define TRETISTA_PROJ_BREAK (1 << 4)       // 踏みつけや体当たりやレーザークロウでコンテナを壊す
#define TRETISTA_PROJ_DASH (1 << 8)        // レーザークロウを構えて突進を始めた
#define TRETISTA_PROJ_DASH_END (1 << 9)    // 突進を終えた

// トレテスタのブレスガス, パイプ, コンテナ, レーザークロウ (src/projectile/tretista.c)
typedef struct TretistaProj {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[12];      // 0xB4
  u32 signals;        // 0xC0, トレテスタ本体からの合図 (TRETISTA_PROJ_*)
} TretistaProj;
static_assert(sizeof(TretistaProj) == sizeof(Projectile));

#endif  // __INCLUDE_PROJECTILE_TRETISTA_H__
