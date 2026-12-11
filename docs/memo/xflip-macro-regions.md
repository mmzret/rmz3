# SET_FACING と SET_FACING_2 の使い分けは ROM の範囲ごとに分かれている

`include/entity_macros.h` の `SET_FACING` と `SET_FACING_2` (と上下版の `SET_YFLIP` / `SET_YFLIP_2`) を使っているファイルを, リンク順 (`ld_script.ld` の `.text` の並び (`src/main.o` より後ろ)) に並べると, 大きなまとまりごとにどちらか片方だけが使われている, 例外はどれもゼロの向きを変える所

原典の書き手の癖を探る材料の 1 つとして残す, ほかにも同じような材料が出てきたら author-habits.md のようなファイルにまとめる予定

数は 2026-12-03 の時点のもの

## 2 つのマクロの違い

処理の中身は同じで, 書き込む順番だけが違う

| マクロ | 書き込む順番 |
|---|---|
| `SET_FACING` | 値を一時変数に受ける → `flags` (`X_FLIP`) → `SET_SPRITE_XFLIP` (`spr.xflip` → `spr.oam.xflip`) |
| `SET_FACING_2` | `SET_SPRITE_XFLIP` (`spr.xflip` → `spr.oam.xflip`) → その式の値で `flags` (`X_FLIP`) |

OBJ の反転を書く `SET_SPRITE_XFLIP(spr, v)` は `((spr).xflip = (v) & 1, (spr).oam.xflip = (v))` という式のマクロで, 値は書いた `spr.oam.xflip` になる, 2 つの向きのマクロはどちらもこれを使い, 違うのは `flags` を先に書くか, OBJ を先に書いてその値で `flags` を書くかだけ, OBJ だけを向きに合わせる所 (entity_motion の 4 関数, vm_command の turn_left / turn_right, vfx/omega_zero) や, ボスの上下反転を戻す所 (`SET_SPRITE_YFLIP(p->spr, FALSE)`) でも単独で使われている

`Entity` での位置は `flags` が 0x0A, `spr.oam` の xflip ビットを含むバイトが 0x4A, `spr.xflip` が 0x4C, asm では `strb` の並びとしてそのまま見える

`SET_FACING_2` は, 初めは `__xflip__ = spr.oam.xflip = (value)` と一時変数に受ける形だった, この形は変数の宣言があるだけでレジスタの割り当てが変わり, `TRUE` / `FALSE` を渡す所の一部 (23 箇所, NON_MATCH の Volteel_Init を含む) がマクロにできず直書きのまま残っていた, `if` の条件に代入を書く形 (今の `if (SET_SPRITE_XFLIP(...))` と同じ展開) にすると, それまで一致していた所の命令は 1 つも変わらずに, その 23 箇所もすべてマクロにできた, 分岐が `(value) & 1` を計算し直すのではなく, 1 ビットのビットフィールドに代入した結果を見ていることは, 変数を渡す所の asm で分かる

命令の順番が変わるので, 一致している関数ではどちらを使うかを ROM が決めている, つまりこの分布はデコンパイルする人の好みではなく, 原典の書き方の分布になっている

## 事実

### 使っている数

| マクロ | ファイル数 | 呼び出しの数 |
|---|---|---|
| `SET_FACING` | 178 | 590 |
| `SET_FACING_2` | 63 | 257 |
| `SET_YFLIP` | 31 | 77 |
| `SET_YFLIP_2` | 4 | 4 |

- X と Y を合わせて, `_2` でない方を使うファイルは 180, `_2` を使うファイルは 63
- **両方を使うファイルは 1 つ** (solid/door_2d_blue), 自分の向きには `SET_FACING`, ゼロの向きには `SET_FACING_2` を使っている
- `SET_YFLIP_2` を使う 4 ファイル (boss/megamilpa, boss/hanumachine, widget/disk_content, widget/disk_modal_border) は, どれも `SET_FACING_2` 側のファイル, `SET_YFLIP` も `SET_FACING` 側にだけある
- マクロを使わずに `xflip`, `oam.xflip`, `flags` を直書きしていた所は, すべてマクロにしてある (直書きは残っていない)

### ディレクトリごと

| ディレクトリ | `SET_FACING` 側 | `SET_FACING_2` 側 |
|---|---|---|
| boss | 0 | 20 |
| widget | 0 | 14 |
| cyberelf | 0 | 13 |
| player/zero (attack, input を含む) | 0 | 5 |
| player/minigame | 0 | 6 |
| game/play | 0 | 1 |
| solid | 18 | 3 (と両方を使う 1) |
| enemy | 55 | 0 |
| enemy/minigame | 4 | 0 |
| vfx | 52 | 0 |
| projectile | 35 | 0 |
| weapon | 15 | 0 |

### リンク順のまとまり

`ld_script.ld` の `.text` で `src/main.o` より後ろに出てくる `.o` は 471 個, 番号はその中での順番

| 範囲 | 番号 | 使うマクロ | ファイル数 |
|---|---|---|---|
| player/zero/input/mode .. player/minigame/zero | 78 – 95 | `_2` | 11 |
| weapon/buster .. weapon/minigame_rod | 97 – 113 | `SET_FACING` | 15 |
| boss/megamilpa .. boss/spearook | 115 – 139 | `_2` | 20 |
| enemy/pantheon_guardian .. solid/toggle_switch_yellow | 141 – 400 | `SET_FACING` | 164 (下の例外の 4 つを除く) |
| cyberelf/max_hp .. game/play/play | 408 – 442 | `_2` | 28 |

- まとまりは 5 つ
- **例外は 4 ファイル**, どれも `SET_FACING` のまとまりの中の solid で, 自分ではなくゼロの向きを変えている所
  - 350 solid/door_2d_blue: 2D の扉を抜ける間, ゼロを扉の向きに向ける (`SET_FACING_2(p->z, TRUE)` / `FALSE`), 自分の向きは `SET_FACING(p, TRUE)`
  - 357 solid/door_3d: 3D の扉を抜けた後, 出口の位置でゼロの向きを決める (`SET_FACING_2(pZero2, TRUE)` / `FALSE`)
  - 368 solid/door_2d_gray_v: door_2d_blue と同じ (`SET_FACING_2(p->z, TRUE)` / `FALSE`)
  - 372 solid/phantom_teleporter: ファントムのテレポーターでゼロを右向きにする (`SET_FACING_2(pZero2, TRUE)`)
  - 同じまとまりのファイルが自分の向きを変える所は, どれも `SET_FACING`
- まとまりの境目には, どちらも使わないファイルが挟まっている
  - 77 player/zero/zero.o (この前は player.o, player/collision.o)
  - 96 weapon/weapon.o
  - 114 boss.o
  - 140 enemy.o
  - 401 – 407 solid の残り 3 つ, pickup.o と pickup/, cyberelf.o
  - 436 – 441 は angle.o, bg0/, intro.o などで, どちらも使わない, その後の 442 game/play/play.o はゼロの向きを変える所で `_2` を使う
- `SET_FACING` 側の 165 ファイルのまとまりは, enemy, projectile, vfx, solid をまたいで 1 つに続いている

`_2` を使うファイル (リンク順)

```
 78 player/zero/input/mode        115 boss/megamilpa           350 solid/door_2d_blue (両方)
 79 player/zero/move              116 boss/omega1w             357 solid/door_3d
 86 player/zero/attack/ladder     117 boss/blazin              368 solid/door_2d_gray_v
 87 player/zero/util              118 boss/childre             372 solid/phantom_teleporter
 89 player/zero/attack/util       119 boss/wormer
 90 player/minigame/fefnir        120 boss/volteel             408 cyberelf/max_hp
 91 player/minigame/phantom       122 boss/deathtanz           409 cyberelf/recover
 92 player/minigame/harpuia       123 boss/hellbat             410 cyberelf/nurse_b
 93 player/minigame/copy_x        125 boss/tretista            411 cyberelf/nurse_b_barrier
 94 player/minigame/leviathan     126 boss/anubis              412 cyberelf/nurse_e
 95 player/minigame/zero          127 boss/pantheon_aqua_mod   413 cyberelf/unk_5
                                  128 boss/cubit               414 cyberelf/stage_effect
                                  130 boss/copy_x              415 cyberelf/power_up
                                  131 boss/glacierle           416 cyberelf/follower
                                  132 boss/blizzack            417 cyberelf/sea_otter
                                  133 boss/omega1g             418 cyberelf/shooter
                                  134 boss/hanumachine         419 cyberelf/shooter_shot
                                  135 boss/omega_zero          420 cyberelf/bird
                                  136 boss/phantom             422 – 435 widget/ (14 ファイル)
                                  139 boss/spearook
                                                               442 game/play/play
```

## 解釈 (まだ仮説)

- ROM の中で連続した範囲ごとにマクロが決まっているので, 書き手やチームが ROM 上のひとかたまりのコードを受け持っていた, という見方とよく合う
  - `_2`: 自機 (Zero), ボス, エルフと UI (widget)
  - `SET_FACING`: 武器と, 敵・弾・VFX・足場の大きなまとまり
- 例外の 4 ファイルはどれもゼロの向きを変える所で, 同じファイルでも自分の向きは `SET_FACING` で変えている (door_2d_blue), ゲーム本体の game/play/play.c でゼロの向きを変える所も `_2` なので, ゼロの向きを変える処理は自機を担当した側の書き方 (あるいは自機側から写した処理) なのかもしれない
- `_2` は直書きがすべてマクロにでき, 同じ形が 257 箇所で一致するので, 原典にも `SET_FACING_2` にあたるマクロがあったと見てよさそう
- 固定小数点の掛け算を `/ 256` (`Q8_MUL`) で書くか `>> 8` (`Q8_MUL_FLOOR`) で書くかは, ROM の範囲ではなく owner (ボスや敵 1 体と, その弾・エフェクト) ごとに揃っていて, `SET_FACING` / `_2` より細かい単位の癖になっている, 詳しくは [q8-mul-by-owner.md](q8-mul-by-owner.md)

## 一致の探し方への使い方

NON_MATCH や NAKED の関数で向きを変える処理を書くときは, そのファイルがリンク順でどのまとまりにあるかを見て, そのまとまりのマクロから試す

## 注意

- 数は grep で数えたもので, NON_MATCH の下書きの中の呼び出しも含む, 下書きがマクロを取り違えている所が残っているかもしれない
- 渡す値によっては, どちらのマクロでも同じ命令になる場所があるかもしれない, そういう場所はどちらが正しいかの証拠にならない
- C になっていない (TODO の) 関数は数に入っていない

## 数え直し方

```sh
grep -rlE "SET_(FACING|YFLIP)\(" src | sed 's/\.c$/.o/' | sort > x1
grep -rlE "SET_(FACING|YFLIP)_2\(" src | sed 's/\.c$/.o/' | sort > x2
comm -12 x1 x2                                                     # 両方を使うファイル (door_2d_blue だけのはず)
awk '/src\/main\.o \(\.text\);/{f=1;next} f&&/^\t}/{exit} f' ld_script.ld | grep -oE "src/[A-Za-z0-9_/]+\.o" | awk '!s[$0]++' > order
awk -v A=x1 -v B=x2 '
  BEGIN { while ((getline l < A) > 0) t[l] = 1; while ((getline l < B) > 0) t[l] = 2 }
  { n++ }
  ($0 in t) {
    k = t[$0]
    if (k != p) { if (p) print fs "(" fn ") .. " ls "(" ln ")  " (p == 2 ? "_2" : "XFLIP") "  x" c; fs = $0; fn = n; c = 0 }
    p = k; ls = $0; ln = n; c++
  }
  END { print fs "(" fn ") .. " ls "(" ln ")  " (p == 2 ? "_2" : "XFLIP") "  x" c }' order
```
