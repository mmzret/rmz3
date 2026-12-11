#ifndef __INCLUDE_VFX_TRIPLE_LASER_WINDOW_H__
#define __INCLUDE_VFX_TRIPLE_LASER_WINDOW_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

// オメガ ZX のトリプルレーザーの窓 (projectile/omega_zx.c が毎フレーム形を書く)
typedef struct TripleLaserWindow {
  ENTITY_HDR;          // 0x00
  ENTITY_RENDER_TASK;  // 0x28
  // 0x74.. は共用体, 共用体のメンバとして読むとどの書き込みとも重なりうる扱いになり, 描画 (TripleLaserWindow_Draw) がループの中で毎回読み直す (原典と同じ)
  union {
    struct {
      s32 left;    // 0x74, 窓の頂点の x (画面のピクセル)
      s32 top;     // 0x78, 窓の頂点の y (画面のピクセル)
      u8* unk_7c;  // 0x7C
      s32 bottom;  // 0x80, 窓の下端の y (画面のピクセル)
    } laser;
    u16 raw[8];
  } u;
} TripleLaserWindow;
static_assert(sizeof(TripleLaserWindow) == sizeof(VFX));

TripleLaserWindow* CreateTripleLaserWindow(Entity*);

#endif  // __INCLUDE_VFX_TRIPLE_LASER_WINDOW_H__
