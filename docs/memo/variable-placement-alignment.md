# グローバル変数の置き場所とアラインメント

agbcc (gcc 2.9 系) で書いたグローバル変数が, 書き方によってどのセクションに置かれ, 何バイトに揃えられるかのメモ

確かめたのは 2026-12-04, agbcc はこのリポジトリの `tools/agbcc/bin/agbcc`, gas は binutils 2.47

## 書き方ごとの置き場所

| 書き方 | 置き場所 | アラインメントを決めるもの |
|---|---|---|
| `int x = 1;`, `int x = 0;` | `.data` | agbcc が出す `.align` (型のアラインメント) |
| `int x;` | COMMON | gas の `.comm` の既定値 |
| `static int x;` | `.bss` | gas の `.lcomm` の既定値 |
| `EWRAM_DATA int x = 0;` | `ewram_data` | agbcc が出す `.align` (型のアラインメント) |
| `EWRAM_DATA int x;` | `.bss` (セクション指定は無視される) | agbcc が出す `.align` (型のアラインメント) |

- 値 0 で初期化した変数も `.data` に `.word 0` として置かれる, 値 0 の変数を `.bss` に回す動き (`-fzero-initialized-in-bss`) は GCC 3.3 ごろに入ったもので, agbcc には無い
- 初期値の無い変数に付けたセクション指定は黙って無視され, COMMON にもならず `.bss` に置かれる, このリポジトリの `EWRAM_DATA` の変数が `= {}` や `= 0` を付けて書かれているのはこのため

## .data (agbcc が揃える)

agbcc は変数ごとに型のアラインメントに合わせた `.align` を出す, gas が自分で詰め物を入れることはない

| 型 | `.align` |
|---|---|
| `char`, `char[n]` | 出ない (1 バイト) |
| `short` | `.align 1` (2 バイト) |
| `int`, `double`, ポインタ | `.align 2` (4 バイト) |
| 構造体 | 中身が `char` だけでも `.align 2` (4 バイト), サイズも 4 の倍数に詰められる |

- 構造体が 4 バイトになるのは `thumb.h` の `STRUCTURE_SIZE_BOUNDARY 32` のため
- 一番大きいアラインメントは `BIGGEST_ALIGNMENT 32` で 4 バイト, `double` も 8 バイトには揃わない
- 文字列リテラルは `CONSTANT_ALIGNMENT` で 4 バイトに揃えられる
- セクションのアラインメント (`sh_addralign`) は中の `.align` の最大値になる, `char` 1 つだけの `.data` は 1

## COMMON (gas が揃える)

agbcc は `thumb.h` の `ASM_OUTPUT_COMMON` で `.comm 名前, サイズ` と出す, 今の gcc と違ってアラインメントの 3 つ目の引数を付けない, サイズは 4 の倍数に切り上げる (`char a;` でも `.comm a, 4`)

gas (ELF) は 3 つ目の引数が無いと, サイズ以上で一番小さい 2 の累乗を上限 16 で使う

| `.comm` のサイズ | アラインメント |
|---|---|
| 1 | 1 |
| 2 | 2 |
| 3, 4 | 4 |
| 5 – 8 | 8 |
| 9 以上 | 16 |

agbcc の C では 4 の倍数に切り上げたサイズが渡るので, 4 以下は 4, 5 – 8 は 8, 9 以上は 16 になる, 大きい変数がみな 16 に揃うのは上限に当たっているため

`.comm y, 100, 4` のように 3 つ目の引数を書けばその値が使われる

## .bss の static 変数 (gas が揃える)

agbcc は `thumb.h` の `ASM_OUTPUT_LOCAL` で `.lcomm 名前,サイズ` と出す, こちらもアラインメントを付けない

gas は `.lcomm` に引数が無いと, サイズ以下で一番大きい 2 の累乗を上限 8 で使う, `.comm` とは決め方も上限も違う

| `.lcomm` のサイズ | アラインメント |
|---|---|
| 1 | 1 |
| 2, 3 | 2 |
| 4 – 7 | 4 |
| 8 以上 | 8 |

## 16 バイトに揃うのは

- 9 バイト以上の COMMON (上の gas の既定値)
- C で `ALIGNED(16)` を付けた変数
- リンカスクリプトで `. = ALIGN(16)` と書いた所, [ld_script.ld](../../ld_script.ld) は `ewram_data` の各ファイルの後に書いているが, これは COMMON の仕様が分かる前に ROM を一致させるために足した仮の指定で, 原典の手がかりではない, EWRAM の変数を COMMON に置き換えれば 9 バイト以上は gas の既定値で 16 に揃うので要らなくなる見込み

## セクション指定と COMMON

- COMMON は名前の付いたセクションではなく, 置き場所の決まっていないシンボルの状態 (`SHN_COMMON`) で, 作れるのは `.comm` だけ, ARM の gas にはセクション名を添える書き方が無いので, 変数 1 つずつを「EWRAM の COMMON」にはできない
- 逆に, 変数は COMMON のままにして, リンカスクリプトで `src/foo.o (COMMON);` を EWRAM の出力セクションに書けば, そのファイルの COMMON を丸ごと EWRAM に置ける, 単位はオブジェクトファイルごと
- このリポジトリの EWRAM の部分には今は `(COMMON)` が無いが, これは `EWRAM_DATA` で仮に置いているためで, 原典がセクション指定で置いていた根拠にはならない, いずれ COMMON (初期値なし) にして `foo.o (COMMON)` を EWRAM に置く形に置き換える予定, 1 つのファイルに COMMON が複数あるものは下の並び順に気をつける

## 同じファイルに COMMON を複数置いたとき

同じ名前を繰り返すと, 1 つのファイルの中では C89 の仮定義の決まりでコンパイラがまとめる

| 書き方 | 結果 |
|---|---|
| `int x;` `int x;` | 1 つにまとまる (`.comm x, 4` が 1 つ) |
| `int x;` `double x;` | コンパイルエラー (`conflicting types for 'x'`) |
| `int x;` `int x = 1;` | 初期値の方が定義になり, COMMON でなく `.data` に置かれる |

ファイルをまたぐと型が食い違っても黙ってまとめられる, `int x;` と `double x;` を別のファイルに書いてリンクすると, エラーも警告も出ずに 8 バイトの `x` が 1 つできる (ld に `--warn-common` を付けたときだけ警告が出る)

違う名前の COMMON はそれぞれ別の `.comm` になるが, リンク後の並び順はソースの順と関係なく名前で決まる, 同じ大きさの配列 4 つを `src/foo.o (COMMON);` で置いて確かめた

| ソースの順 | リンク後の並び |
|---|---|
| a b c d | b c d a |
| d c b a | b c d a |
| p q r s | p r s q |
| gFoo gBar gBaz gQux | gBaz gQux gFoo gBar |
| gQux gBaz gBar gFoo | gBaz gQux gFoo gBar |

- GNU ld がシンボル名のハッシュ表をたどる順で場所を割り振っていると考えられる, 変数の名前を変えるだけで並び順 (アドレス) が変わることがある
- このリポジトリで IWRAM に置いている COMMON はどのファイルも 1 つずつ (`gSystemBuffer`, `gIntrManager`, `gProcessManager`, `gPaletteManager`, `gOamManager`, `gHitboxManager`, `gProjectiles`, `gEnemies`, `gVFXs`) なので, この問題は起きない, ファイルの順はリンカスクリプトの `(COMMON)` の並びで決まる
- 1 つのファイルに COMMON を複数置く形にすると, 名前を付け直しただけで ROM が一致しなくなり得る
- ld の版でこの順が変わる可能性があり, 原典の ld が同じ順だったかは確かめていない

## gas の既定値が効くのは古い gcc だから

- gcc はドライバの中で `cpp` → `cc1` → `as` → `ld` と呼ぶので, 原典の開発者が普通にビルドしても `.comm` と `.lcomm` は gas が受け取る, このリポジトリが `cpp`, agbcc, `as` を別々に呼んでいることとは関係ない
- 今の GCC は `.comm x, 100, 4` のようにアラインメントを明示するので, gas の既定値はほとんど使われない, GCC 10 からは `-fno-common` が既定で, 初期値の無いグローバル変数は COMMON でなく `.bss` の普通の定義になる (別のファイルで同じ名前を定義すると multiple definition のエラー)
- Clang/LLVM は内蔵のアセンブラで `.o` を直接作り, アラインメントもコード生成の段階で決める

## 注意

- 原典を作ったころの gas が同じ既定値だったかはソースでは確かめていない, 今の gas で ROM が一致しているので, 配置に効く範囲では同じ動きだったと考えられる
- gas のソースのどこで既定値を決めているかも見ていない

## 確かめ方

```sh
# agbcc が出すアセンブリを見る
tools/agbcc/bin/agbcc -O2 t.c -o t.s

# .comm の既定のアラインメントを見る (COM の行の 2 列目がアラインメント)
printf '.comm a, 5\n.comm b, 12\n' > g.s
arm-none-eabi-as g.s -o g.o && arm-none-eabi-readelf -sW g.o

# セクションのアラインメントを見る (Al の列)
arm-none-eabi-readelf -SW t.o

# COMMON のリンク後の並びを見る
printf 'SECTIONS { . = 0x3000000; iwram : { t.o(COMMON) } . = 0x8000000; .text : { *(.text) } }\n' > l.ld
arm-none-eabi-ld -T l.ld -e f t.o -o t.elf && arm-none-eabi-nm -n t.elf | grep ' B '

# オブジェクトごとの COMMON を見る
arm-none-eabi-readelf -sW build/rmz3/src/vfx.o | awk '$7 == "COM"'
```
