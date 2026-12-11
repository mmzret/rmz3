#ifndef __INCLUDE_VFX_EXCEED_BUSTER_NEO_WINDOW_H__
#define __INCLUDE_VFX_EXCEED_BUSTER_NEO_WINDOW_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

// オメガ ZX の X が撃つエクシードバスターネオのレーザーの光の帯を, WIN1 で描く窓
// 画面の左端から x までの 32 ラインの帯で, enemy/omega_zx_x.c が毎フレーム x, top, inset を書く
typedef struct ExceedBusterNeoWindow {
  ENTITY_HDR;          // 0x00
  ENTITY_RENDER_TASK;  // 0x28
  // 0x74.. は共用体, 共用体のメンバとして読むとどの書き込みとも重なりうる扱いになり, 描画 (ExceedBusterNeoWindow_Draw) がループの中で毎回読み直す (原典と同じ)
  union {
    struct {
      s32 x;         // 0x74, 窓の右端の基準 X
      s32 top;       // 0x78, 窓の帯の上端のライン
      s32 inset;     // 0x7C, 帯の上下から削るライン数
      u8 unk_80[4];  // 0x80
    } window;
    u16 raw[8];
  } u;
} ExceedBusterNeoWindow;
static_assert(sizeof(ExceedBusterNeoWindow) == sizeof(VFX));

ExceedBusterNeoWindow* CreateExceedBusterNeoWindow(Entity*);

#endif  // __INCLUDE_VFX_EXCEED_BUSTER_NEO_WINDOW_H__
