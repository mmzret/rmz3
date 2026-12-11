#ifndef __INCLUDE_WIDGET_CURSOR_TRIANGLE_H__
#define __INCLUDE_WIDGET_CURSOR_TRIANGLE_H__

#include "gba/gba.h"
#include "types.h"

struct GameState;

// 三角形のカーソルの種類 (work[0])
enum TriangleCursorKind {
  TRIANGLE_CURSOR_ELF_UP,       // ▲, エルフのリストの上にまだ項目がある
  TRIANGLE_CURSOR_ELF_DOWN,     // ▼, エルフのリストの下にまだ項目がある
  TRIANGLE_CURSOR_ELF_LIST,     // ▶, エルフのタブとリストのカーソル
  TRIANGLE_CURSOR_DISK_UP,      // ▲, ディスク解析のリストの上にまだ項目がある
  TRIANGLE_CURSOR_DISK_DOWN,    // ▼, ディスク解析のリストの下にまだ項目がある
  TRIANGLE_CURSOR_ELF_CONFIRM,  // ▶, エルフを使うかどうかの確認のカーソル
};

Entity* CreateTriangleCursor(struct GameState* g, u8 kind);

#endif  // __INCLUDE_WIDGET_CURSOR_TRIANGLE_H__
