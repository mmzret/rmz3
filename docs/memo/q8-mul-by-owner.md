# Q8_MUL と Q8_MUL_FLOOR の使い分けは owner ごとに揃っている

固定小数点の掛け算を, 256 で割り戻すのに `/ 256` で書くか `>> 8` で書くかは, ファイルの中で混ざらず, さらに同じ owner のファイルはリンク順で離れていても同じ側に揃っている

owner (ボスや敵 1 体と, その弾・腕・エフェクトなどのファイルをまとめた単位) の定義と, ほかの癖と並べた表は [owner-habits.md](owner-habits.md)

原典の書き手の癖を探る材料として [xflip-macro-regions.md](xflip-macro-regions.md) と並べて残す

数は 2026-12-03 の時点のもの

## 2 つのマクロの違い

`include/global.h` にある

| マクロ | 展開 | 負の値の切り捨て | 命令 |
|---|---|---|---|
| `Q8_MUL(a, b)` | `(a) * (b) / 256` | 0 に向けて | `cmp` と `bge` で負のときだけ 255 を足してから `asr #8` |
| `Q8_MUL_FLOOR(a, b)` | `((a) * (b)) >> 8` | -∞ に向けて | `asr #8` だけ |

命令が違うので, 一致している関数ではどちらで書かれていたかを ROM が決めている, `SIN` / `COS` に長さを掛けて 256 で割り戻す所 (極座標の成分) も同じ 2 通りに分かれる

## 事実

### 使っている数

| マクロ | ファイル数 | 呼び出しの数 |
|---|---|---|
| `Q8_MUL` | 38 | 158 |
| `Q8_MUL_FLOOR` | 70 | 389 |

- **両方を使うファイルは 0**
- `src/lib/m4a.c` (サウンドライブラリ) の `>> 8` の 2 箇所はマクロにしていないので数えていない

### リンク順ではまとまらない

`ld_script.ld` の `.text` の並び (`src/main.o` より後ろ)に置くと, boss, enemy, projectile, vfx のどの範囲でも 2 つが入り混じる, `SET_FACING` / `SET_FACING_2` のような大きなまとまりにはならない

### owner ごとには揃う

ファイルが 2 つ以上ある owner は, どれも全部のファイルが同じ側, 例外は見つかっていない (番号はリンク順)

`Q8_MUL` (`/ 256`) の owner

| owner | ファイル |
|---|---|
| チルドレ | 118 boss/childre, 160 enemy/childre_obj |
| ベビーエルフ | 121 boss/baby_elf, 228 projectile/baby_elf, 299 vfx/baby_elf |
| アヌビス | 126 boss/anubis, 235 projectile/anubis_rod |
| グラチャーレ | 131 boss/glacierle, 180 enemy/glacierle_arm |
| ファントム | 136 boss/phantom, 255 projectile/phantom |
| オメガゼロ | 253 projectile/omega_zero, 326 vfx/omega_zero |
| シェルクローラー | 206 enemy/shellcrawler, 334 vfx/shellcrawler |
| キャノンホッパー | 207 enemy/cannon_hopper, 335 vfx/cannon_hopper |
| レヴィアタンのミニゲーム | 94 player/minigame/leviathan, 209 enemy/minigame/leviathan |

`Q8_MUL_FLOOR` (`>> 8`) の owner

| owner | ファイル |
|---|---|
| オメガ第1形態 (W) | 116 boss/omega1w, 149 enemy/omega1w_hand, 219 projectile/omega1w_laser, 287 vfx/omega1w |
| オメガ第1形態 (G) | 133 boss/omega1g, 194 enemy/omega1g_sword, 248 projectile/omega1g_laser, 320 vfx/omega1g |
| オメガZX | 137 boss/omega_zx, 201 enemy/omega_zx_x, 256 projectile/omega_zx, 331 vfx/omega_zx |
| ブレイジン | 117 boss/blazin, 224 projectile/blazin |
| ヴォルティール | 120 boss/volteel, 227 projectile/volteel |
| ヘルバット | 123 boss/hellbat, 230 projectile/hellbat |
| トレテスタ | 125 boss/tretista, 234 projectile/tretista, 308 vfx/tretista |
| キュービット | 128 boss/cubit, 237 projectile/cubit, 312 vfx/cubit |
| パンテオン・アクア | 159 enemy/pantheon_aqua, 294 vfx/pantheon_aqua |
| パンテオン・ボマー | 185 enemy/pantheon_bomber, 250 projectile/pantheon_bomber |
| キャリービーG | 192 enemy/carrybee_g, 252 projectile/carrybee_g_missile |
| ハルピュイアのミニゲーム | 92 player/minigame/harpuia, 210 enemy/minigame/harpuia |
| サイバーエルフ | 407 cyberelf, 412 – 420 cyberelf/ の 7 ファイル |

ファイルが 1 つだけの owner

- `Q8_MUL`: boss の deathtanz, spearook, bee_server, projectile/hanumachine, enemy の shrimpolin, lemmingles, snakecord, heavy_cannon_ball, mellnet, mettaur, shotloid, pantheon_aqua_mod_obj, projectile の lemon, grand_cannon_bomb, unk_07, vfx の tiun_tiun, unk_68, boss_explosion, solid/structural_steel
- `Q8_MUL_FLOOR`: enemy の shotcounter, batring, sharkseal_x, hammer, shelluno, puffy, mothjiro, claveker, petatria, cattatank, boss_slashed_half, vfx の flame_effect, ice_effect, ballchain, circle_window, copy_x_laser, ciel_bonus, triple_laser_window, weapon の buster, shield_fly, player/zero/util
- システム側はどれも `Q8_MUL_FLOOR`: hitbox, world, ステージの map_def (ocean, area_x2, energy_facility, snowy_plains, giant_elevator), bg0/msg_window, intro

ボスだけを並べると

- `Q8_MUL`: チルドレ, ベビーエルフ, デスタンツ, アヌビス, グラチャーレ, ファントム, スピルーク, オメガゼロ, ハヌマシーン (弾)
- `Q8_MUL_FLOOR`: オメガ第1形態 (W, G), オメガZX, ブレイジン, ヴォルティール, ヘルバット, トレテスタ, キュービット

## 解釈 (まだ仮説)

- owner ごとに揃い, ROM の範囲ごとには揃わないので, ボスや敵を 1 体ずつ担当した人が, 本体から弾・エフェクトまでを書いた, という見方とよく合う, 本体と弾やエフェクトは ROM の上では離れて置かれている (リンク順がディレクトリごとになっている) ので, 書いた人の単位はリンク順には出てこない
- [xflip-macro-regions.md](xflip-macro-regions.md) の `SET_FACING` / `SET_FACING_2` は ROM の大きな範囲 (ボス全体, 敵・弾・VFX の全体) で分かれていて, こちらはそれより細かい, 2 つは別の単位の癖 (チームのマクロと, 個人の書き方?) なのかもしれない
- オメガは, 第1形態とオメガZX (第2形態) が `>> 8`, オメガゼロ (第3形態) が `/ 256` で, 形態ごとに書いた人が違うのかもしれない
- システム側, サイバーエルフ, 武器, ゼロはどれも `>> 8` で, ボスの一部と同じ側
- ゼロの x と比べるときの左右の順番も `Q8_MUL` の側と対応している (`>> 8` はゼロを左, `/ 256` は自分を左), 詳しくは [zero-x-compare-order.md](zero-x-compare-order.md)

## 一致の探し方への使い方

NON_MATCH や NAKED の関数で固定小数点の掛け算を書くときは, まず同じファイルのほかの関数, 次に同じ owner のほかのファイルが `Q8_MUL` と `Q8_MUL_FLOOR` のどちらを使っているかを見て, そちらから試す

## 注意

- 数えたのはマクロにしてある所だけ, `/ 256` も `>> 8` も使っていない owner (コピーXの本体など) はどちらとも言えない
- owner のまとめ方はファイル名から判断した, 名前が同じでも別の物 (あるいは名前が違っても同じ物) が混ざっているかもしれない
- C になっていない (TODO の) 関数と, NON_MATCH の下書きの中の取り違えは確かめていない

## 数え直し方

```sh
grep -rlE "Q8_MUL\("       src | sed 's/\.c$/.o/' | sort > d
grep -rlE "Q8_MUL_FLOOR\(" src | sed 's/\.c$/.o/' | sort > f
comm -12 d f                                                       # 両方を使うファイル (0 のはず)
awk '/src\/main\.o \(\.text\);/{f=1;next} f&&/^\t}/{exit} f' ld_script.ld | grep -oE "src/[A-Za-z0-9_/]+\.o" | awk '!s[$0]++' > order
awk -v A=d -v B=f '
  BEGIN { while ((getline l < A) > 0) t[l] = "/256"; while ((getline l < B) > 0) t[l] = ">>8" }
  { n++ }
  ($0 in t) { print n, t[$0], $0 }' order
```
