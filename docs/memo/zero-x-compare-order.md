# ゼロの x と比べるときの左右の順番はファイルごとに揃っている

ゼロ (`pZero2`) と自分の x 座標を比べるとき, 同じ意味の比較を

- ゼロを左に書く: `pZero2->pos.x > (p->pos).x`
- 自分を左に書く: `(p->pos).x < pZero2->pos.x`

のどちらで書くかが, ファイルの中ではほぼ揃っていて, [q8-mul-by-owner.md](q8-mul-by-owner.md) の `Q8_MUL` / `Q8_MUL_FLOOR` の側とも対応している

原典の書き手の癖を探る材料として [xflip-macro-regions.md](xflip-macro-regions.md), [q8-mul-by-owner.md](q8-mul-by-owner.md) と並べて残す, owner の定義と, ほかの癖と並べた表は [owner-habits.md](owner-habits.md)

数は 2026-12-03 の時点のもの

## 書き方で命令が変わること

左右を入れ替えると, 2 つの座標を読み込む順番, `cmp` のオペランドの順番, 分岐の命令 (`bge` と `ble` など) が変わる

偽陽性 (どちらで書いても同じ命令になる所) を除くために, 一致している関数の中の比較を 1 箇所ずつ左右反対に書き換えて, その関数の命令が変わるかを確かめた, **150 箇所すべてで命令が変わった**ので, ここで数えている書き方はどれも ROM が決めたもの

型の取り違えによる偽陽性も起きにくい, 両辺が同じ `pos.x` (s32) なので

## 事実

### 数

- 対象は MATCHING の関数の中で, `pZero2->pos.x` と自分の `pos.x` を直接比べている所 (`<`, `>`, `<=`, `>=`)
- 150 箇所, 51 ファイル, ゼロを左が 94, 自分を左が 56
- 2 箇所以上あるファイルは 33 (その中の比較は 132 箇所)

### 偶然との比較

ラベル (ゼロを左 / 自分を左) を全体で 2 万回並べ替えて, ファイルの大きさはそのままに配り直したときと比べた

| | 実際 | 偶然なら (平均) |
|---|---|---|
| 片方だけを使うファイル | 27 / 33 | 10.3 |
| ファイルの多数派に入る箇所 | 125 / 132 | 93.6 |

2 万回の中で実際以上に揃ったことは 1 度もなかった (p < 0.0001)

混ざる 6 ファイルも大きく偏っている

| ファイル | ゼロを左 | 自分を左 |
|---|---|---|
| boss/copy_x | 16 | 1 |
| boss/blizzack | 5 | 1 |
| boss/hellbat | 4 | 1 |
| enemy/pantheon_aqua | 1 | 4 |
| enemy/pantheon_hunter | 3 | 2 |
| enemy/shelluno | 1 | 2 |

### Q8_MUL との対応

`Q8_MUL` と `Q8_MUL_FLOOR` のどちらかを使うファイル 23 個で, ファイルの多数派と突き合わせた

| | ゼロを左 | 自分を左 |
|---|---|---|
| `Q8_MUL_FLOOR` (`>> 8`) | 13 | 4 |
| `Q8_MUL` (`/ 256`) | 1 | 5 |

Fisher の正確検定 (両側) で p ≈ 0.018, `>> 8` 側でも自分を左に書く 4 ファイル (enemy の pantheon_aqua, shelluno, omega1g_sword, petatria) は, どれも比較が 1 – 5 箇所と少ないか, 混ざっているファイル

### ボス

| ゼロを左 | 自分を左 |
|---|---|
| ブレイジン, ヴォルティール, ヘルバット, トレテスタ, キュービット (どれも `>> 8`) | グラチャーレ, ファントム, スピルーク (どれも `/ 256`) |
| コピーX, ブリザック, 改造パンテオンアクア (`Q8_MUL` を使っていない) | ハヌマシーン, オメガゼロ (本体は `Q8_MUL` を使っていないが, 弾や VFX は `/ 256`) |

### ファイルごと (リンク順)

番号は `ld_script.ld` の `.text` の並び (`src/main.o` より後ろ), 右の 2 列はそのファイルの Q8 と xflip の側

```
117 boss/blazin                Z  2:0  >>8   _2
120 boss/volteel               Z  4:0  >>8   _2
123 boss/hellbat               Z  4:1  >>8   _2
125 boss/tretista              Z  6:0  >>8   _2
127 boss/pantheon_aqua_mod     Z  1:0  -     _2
128 boss/cubit                 Z  4:0  >>8   _2
130 boss/copy_x                Z 16:1  -     _2
131 boss/glacierle             P  0:1  /256  _2
132 boss/blizzack              Z  5:1  -     _2
134 boss/hanumachine           P  0:7  -     _2
135 boss/omega_zero            P  0:2  -     _2
136 boss/phantom               P  0:1  /256  _2
139 boss/spearook              P  0:3  /256  _2
141 enemy/pantheon_guardian    Z  1:0  -     XFLIP
142 enemy/pantheon_hunter      Z  3:2  -     XFLIP
144 enemy/shotcounter          Z  2:0  >>8   XFLIP
145 enemy/batring              Z  4:0  >>8   XFLIP
146 enemy/piller_cannon        P  0:4  -     XFLIP
151 enemy/lamplort             Z  3:0  -     XFLIP
152 enemy/gyro_cannon          P  0:1  -     XFLIP
155 enemy/top_gabyoall         Z  2:0  -     XFLIP
156 enemy/sharkseal_x          Z  3:0  >>8   XFLIP
159 enemy/pantheon_aqua        P  1:4  >>8   XFLIP
163 enemy/purple_nerple        P  0:1  -     XFLIP
167 enemy/shelluno             P  1:2  >>8   XFLIP
171 enemy/beetank              Z  1:0  -     XFLIP
172 enemy/swordy               Z  2:0  -     XFLIP
173 enemy/puffy                Z  1:0  >>8   XFLIP
176 enemy/mellnet              P  0:1  /256  XFLIP
177 enemy/hell_bouncer         P  0:2  -     XFLIP
178 enemy/pantheon_zombie      P  0:2  -     XFLIP
179 enemy/pantheon_aqua_mod_obj Z 1:0  /256  XFLIP
185 enemy/pantheon_bomber      Z  1:0  >>8   -
186 enemy/hanumachine_obj      P  0:2  -     XFLIP
188 enemy/mothjiro             Z  1:0  >>8   XFLIP
194 enemy/omega1g_sword        P  0:1  >>8   XFLIP
195 enemy/generator_cannon     P  0:2  -     XFLIP
196 enemy/deathlock            P  0:2  -     XFLIP
197 enemy/claveker             Z  5:0  >>8   -
199 enemy/petatria             P  0:1  >>8   XFLIP
203 enemy/shotloid             P  0:3  /256  XFLIP
205 enemy/pantheon_fist        P  0:4  -     XFLIP
208 enemy/cattatank            Z 13:0  >>8   XFLIP
225 projectile/blazin_tail     Z  2:0  -     XFLIP
353 solid/heavy_cannon         P  0:1  -     XFLIP
360 solid/anubis_coffin        Z  1:0  -     -
371 solid/turtloid_s           P  0:1  -     XFLIP
377 solid/mob_npc              P  0:1  -     XFLIP
389 solid/volcano_container    Z  2:0  -     -
395 solid/anatre_cube          Z  2:0  -     -
403 solid/childre_ship         P  0:2  -     -
```

Z はゼロを左, P は自分を左, 数はゼロを左 : 自分を左

## 解釈 (まだ仮説)

- ファイルの中で揃い, `Q8_MUL` の側とも対応するので, [q8-mul-by-owner.md](q8-mul-by-owner.md) と同じく, 担当した人の手癖が出ていると見るのが自然, `>> 8` で割り戻す人はゼロを左に, `/ 256` で割り戻す人は自分を左に書く傾向がある
- [xflip-macro-regions.md](xflip-macro-regions.md) の `SET_FACING` / `_2` とは対応しない (ボスはどちらの書き方でも `_2`, 敵はどちらでも `SET_FACING`), xflip はファイルの種類ごとのひな形, こちらと Q8 は人の癖, という見方と合う
- `Q8_MUL` を使わないボスにも手がかりが増えた, コピーXとブリザックは `>> 8` 組の書き方, ハヌマシーンとオメガゼロ は `/ 256` 組の書き方 (どちらも弾や VFX が `/ 256` なので owner の見方とも合う)

## 一致の探し方への使い方

NON_MATCH や NAKED の関数でゼロとの位置を比べるときは, まず同じファイルの一致している関数の書き方, なければ同じ owner や `Q8_MUL` の側から, どちらを左に書くかを決めて試す

## 注意

- 比較が 1 – 2 箇所しかないファイルは, 1 つずつの重みが弱い
- 差を取ってから比べる所 (`dx = pZero2->pos.x - p->pos.x; if (dx > 0)`) や, 座標をローカル変数に写してから比べる所は数えていない
- 自分の座標を `p` 以外の名前 (`q`, `parent` など) で持っている所や, y 座標の比較も数えていない
- NON_MATCH と NAKED の関数は数えていない

## 数え直し方

1. MATCHING の関数の中から, 次の形を探す (左右の片方が `pZero2->pos.x`, もう片方が `(p->pos).x` か `p->pos.x`)

   ```
   (pZero2->pos\.x|\(p->pos\)\.x|p->pos\.x)\s*([<>]=?)\s*(pZero2->pos\.x|\(p->pos\)\.x|p->pos\.x)
   ```

2. 1 箇所ずつ左右を入れ替え (`a > b` を `b < a`, `a >= b` を `b <= a`), その `.o` だけを `make` して, その関数の逆アセンブルが変わるかを見る, 変わらない所は数えない, 終わったらソースを戻す
3. 残った所で, ファイルごとの片方だけを使うファイルの数を, ラベルを並べ替えたときの分布と比べる
