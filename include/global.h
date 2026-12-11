#ifndef __INCLUDE_GLOBAL_H__
#define __INCLUDE_GLOBAL_H__

#include "constants/constants.h"
#include "definition.h"
#include "gba/gba.h"
#include "random.h"
#include "sound.h"
#include "system_data.h"
#include "trig.h"
#include "types.h"

// Prevent cross-jump optimization.
// 基本的に使わないこと, 一致しても原典の形がわかったことにはならず, 本当の答え (文の並び, ブロックの形, 型, 変数の分け方) を探すのをやめてしまうだけ
// 中身の空のインラインアセンブリ, 命令は1つも出さないが, コンパイラには「中身の分からない命令が1つある」ように見える
// 出力の無い asm は gcc では volatile 扱いで消されも動かされもしないので, ここをまたいだ命令の入れ替えが止まり,
// 似た末尾のコードを1つにまとめる最適化 (cross-jump, 分岐の両側で同じ命令列が続くとき片方へ飛ばして共有する) もここで止まる
// pret (pokeemerald など) から写してきたもので, 解析する側が一致させるために用意した道具, 製品のコードに意味のない asm("") を書く理由はまず無く, 原典にあったとは考えにくい
// 自然な形で一致しないなら NON_MATCH のまま残す, これで一致させて MATCHING にはしない
// 例外的に使うときは「原典の形を突き止められずに強引に一致させた」目印として扱い, そのことと試した形を関数の上に書く
// DEBUG_PRINT とは別物, あちらは製品版で中身が消えたデバッグ用マクロの名残という原典の形の推測で, 効き方も違う (あちらはループの印を置いてブロックを区切るだけ)
// 片方で一致する箇所がもう片方でも一致するとは限らない, 今 (2026-11-27) のところ src で使っている箇所は無い
#define BLOCK_CROSS_JUMP asm("");

// 製品版で中身が消えたデバッグ出力の名残, 空の do {} while (0) だけが残っている
// 命令は1つも出さないが, ここで処理のまとまり (基本ブロック) が切れるので, まわりの命令の並びやレジスタの選び方が変わることがある
// 例: PlaySound の入口, 引数 id は u16 なので上位16ビットを消して使い, 関数の呼び出しのあとも使うので r4 に置く
//   マクロ無し:                マクロ有り (原典と同じ):
//     lsls r0, r0, #0x10         lsls r0, r0, #0x10
//     lsrs r2, r0, #0x10         lsrs r4, r0, #0x10
//     adds r4, r2, #0x0
// マクロが無いと, いったん r2 に作ってから r4 へ写すので命令が1つ増える
// 元のマクロの名前と引数は分からないので推測
#define DEBUG_PRINT(msg) \
  do {                   \
  } while (0)

// tools/preproc
#if defined(__APPLE__) || defined(__CYGWIN__) || defined(__INTELLISENSE__)
// We define these when using certain IDEs to fool preproc
#define _(x) {x}   // _("string") is converted to charmap.txt by tools/preproc
#define __(x) {x}  //  __("string") is converted to charmap.txt by tools/preproc, but without a null terminator
#define INCBIN(...) {0}
#define INCBIN_U8 INCBIN  // e.g. const u8 Piyo_Tiles[] = INCBIN_U8("hoge/fuga/piyo.4bpp");
#define INCBIN_U16 INCBIN
#define INCBIN_U32 INCBIN
#define INCBIN_S8 INCBIN
#define INCBIN_S16 INCBIN
#define INCBIN_S32 INCBIN
#endif

#define INCASM(file) \
  asm(".section .text\n\
  .include \"" file  \
      "\"\n\
          .align 2, 0\n    \
 .syntax divided\n");

// NAKED void funcXXX(void) { INCFUNC("asm/func/funcXXX.inc"); }
#define INCFUNC(file) \
  asm(".syntax unified\n\
  .include \"" file   \
      "\"\n\
    .align 2, 0\n    \
 .syntax divided\n");

#define Q8(n) ((s32)((n) * 256))  // 8-bit fractional fixed-point

// Q8 の値どうしを掛ける (結果も Q8), 256 で割り戻すので負の値は 0 に向けて切り捨てる
// 例: Q8_MUL(d, PIXEL(2.5)) は長さ 256 の向き d に速さ 2.5px を掛ける, Q8_MUL(Q8(0.98), v) は v を 0.98 倍にする
// 掛ける順番が変わると一致しないことがあるので, a と b は ROM の命令に合わせる
#define Q8_MUL(a, b) ((a) * (b) / 256)

// Q8_MUL と同じく掛けるが, 割り戻すのを >> 8 で行うので, 負の値は 0 ではなく -∞ に向けて切り捨てる
// / 256 と >> 8 のどちらで書かれているかは ROM の命令で決まる, Q8_MUL と取り替えると一致しない
#define Q8_MUL_FLOOR(a, b) (((a) * (b)) >> 8)

#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#if MODERN
#define abs(x) (((x) < 0) ? -(x) : (x))
#else
// abs is built-in
#endif

#define _(x) (x)  // For preproc
#define DISK_ID(diskno) (diskno - 1)
#define TILE_POS(coord) ((coord) >> 12)  // coord を 16px のタイル単位に
#define PIXEL(pixel) (Q8(pixel))         // px -> gamecoord
#define MAX_X (PIXEL(64 * DISPLAY_WIDTH))
#define MAX_Y (PIXEL(64 * DISPLAY_HEIGHT))

#define MOTION(spr, idx) (((spr) << 8) | (idx))
#define GAMEMODE(m0, m1, m2, m3) ((m3 << 24) | (m2 << 16) | (m1 << 8) | m0)

#define MISSION_COUNT 12
#define STAGE_COUNT 18  // Stage0 + ベース含む

#define PTR_U32(p) ((u32)(void*)(p))

// 自己相対ポインタ(Self-relative pointer)
#define SELF_REL_PTR(ptr32) ((void*)((char*)(ptr32) + *((u32*)(ptr32))))

#define POW2(n) ((n) * (n))

#endif  // __INCLUDE_GLOBAL_H__
