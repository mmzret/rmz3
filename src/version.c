#include "global.h"

// ビルドした日時, どこからも使われない
// 原典は __DATE__ " " __TIME__ (コンパイルした日時に置き換わるマクロ) と書いていたと思われる, 一致させるビルドでは日時が変わらないよう文字列で書く
#if MODERN
static const char sBuildDateTime[] = __DATE__ " " __TIME__;
#else
static const char sBuildDateTime[] = "Mar 20 2004 01:33:22";  // 0x08338CA8
#endif
