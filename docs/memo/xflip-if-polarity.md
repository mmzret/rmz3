# X_FLIP の if/else を肯定と否定のどちらで書くかはファイルごとに揃っている

向きで分ける `if/else` を

- 肯定で書く: `if (p->flags & X_FLIP) { 右向き } else { 左向き }`
- 否定で書く: `if (!(p->flags & X_FLIP)) { 左向き } else { 右向き }`

のどちらで書くかが, ファイルの中ではほぼ揃っていて, [q8-mul-by-owner.md](q8-mul-by-owner.md) の `Q8_MUL` / `Q8_MUL_FLOOR` の側とも対応している

原典の書き手の癖を探る材料として残す, owner の定義と, ほかの癖と並べた表は [owner-habits.md](owner-habits.md)

数は 2026-12-03 の時点のもの

## 書き方で命令が変わること

肯定と否定を入れ替えると (ブロックの中身も入れ替える), 分岐の命令と, 2 つのブロックの並びが変わる

一致している関数の中の単純な `if/else` (どちらのブロックにも `{}` が入っていないもの) 202 箇所を 1 箇所ずつ入れ替えて, その `.o` の命令が変わるかを確かめた

- 191 箇所で命令が変わった, ここで数えているのはこの 191 箇所
- 11 箇所は入れ替えても同じ命令になった (boss/cubit, boss/hellbat, enemy/capsule_cannon, enemy/hell_bouncer, enemy/pantheon_aqua, enemy/piller_cannon), どちらで書いても一致するので証拠にならず, 数えていない

## 事実

### 数

- 191 箇所, 65 ファイル, 肯定が 127, 否定が 64
- 2 箇所以上あるファイルは 36

### 偶然との比較

ラベル (肯定 / 否定) を全体で 2 万回並べ替えて, ファイルの大きさはそのままに配り直したときと比べた

| | 実際 | 偶然なら (平均) |
|---|---|---|
| 片方だけを使うファイル | 31 / 36 | 9.1 |

2 万回の中で実際以上に揃ったことは 1 度もなかった (p < 0.0001)

混ざる 5 ファイル

| ファイル | 肯定 | 否定 |
|---|---|---|
| boss/cubit | 1 | 11 |
| boss/volteel | 1 | 6 |
| boss/glacierle | 3 | 1 |
| projectile/tretista | 3 | 1 |
| enemy/pantheon_guardian | 1 | 1 |

### ほかの癖との対応

ファイルの多数派で突き合わせた (Fisher の正確検定, 両側)

| | 肯定 | 否定 | |
|---|---|---|---|
| `Q8_MUL` (`/256`) | 9 | 1 | p ≈ 0.004 |
| `Q8_MUL_FLOOR` (`>>8`) | 4 | 11 | |

| | 肯定 | 否定 | |
|---|---|---|---|
| ゼロを左 (Z) | 3 | 10 | p ≈ 0.19 |
| 自分を左 (P) | 5 | 4 | |

- `>>8` の人は否定, `/256` の人は肯定で書く傾向がある
- [zero-x-compare-order.md](zero-x-compare-order.md) の Z / P とは, Z 側は否定に寄るが P 側は半々で, はっきりした対応とは言えない
- `>>8` なのに肯定のファイル 4 つのうち 3 つは weapon/buster, weapon/shield_fly, cyberelf で, プレイヤー側 (ゼロ, 武器, エルフ) はほかのファイルもどれも肯定

### ボス

| 否定 | 肯定 |
|---|---|
| ブレイジン, ヴォルティール, ヘルバット, トレテスタ, キュービット (どれも `>>8` で Z) | チルドレ, デスタンツ, アヌビス, グラチャーレ, スピルーク (どれも `/256`), ハヌマシーン (P) |
| | コピーX, ブリザック (どちらも Z, コピーXは `>>8`) |

- コピーXは本体 (10 箇所) も弾 (projectile/copy_x_shot_* など 5 ファイル) も全部肯定で, Q8 と比較の側 (`>>8`, Z) と食い違う
- トレテスタは本体が否定 (4 箇所), 弾 (projectile/tretista) が肯定寄り (3 : 1) で, owner の中で分かれている

### ファイルごと (リンク順)

番号は `ld_script.ld` の `.text` の並び (`src/main.o` より後ろ), 数は肯定 : 否定, 右の 2 列はそのファイルの Q8 と比較の側

```
 75 player/collision                pos  7:0   -     -
 78 player/zero/input/mode          pos  1:0   -     -
 79 player/zero/move                pos  4:0   -     -
 83 player/zero/attack/ground/dash  pos  3:0   -     -
 97 weapon/buster                   pos  4:0   >>8   -
 99 weapon/shield                   pos  1:0   -     -
101 weapon/shield_fly               pos  6:0   >>8   -
102 weapon/saber_wave               pos  1:0   -     -
105 weapon/soul_launcher            pos  1:0   -     -
107 weapon/blizzard_arrow           pos  3:0   -     -
108 weapon/throw_blade              pos  1:0   -     -
109 weapon/shield_sweep             pos  1:0   -     -
110 weapon/rod_hit_burst            pos  2:0   -     -
111 weapon/saber_smash_elec         pos  1:0   -     -
117 boss/blazin                     neg  0:5   >>8   Z
118 boss/childre                    pos  1:0   /256  -
120 boss/volteel                    neg  1:6   >>8   Z
122 boss/deathtanz                  pos  1:0   /256  -
123 boss/hellbat                    neg  0:4   >>8   Z
125 boss/tretista                   neg  0:4   >>8   Z
126 boss/anubis                     pos  1:0   /256  -
128 boss/cubit                      neg  1:11  >>8   Z
130 boss/copy_x                     pos  10:0  -     Z
131 boss/glacierle                  pos  3:1   /256  P
132 boss/blizzack                   pos  1:0   -     Z
134 boss/hanumachine                pos  11:0  -     P
139 boss/spearook                   pos  2:0   /256  P
141 enemy/pantheon_guardian         =    1:1   -     Z
142 enemy/pantheon_hunter           pos  1:0   -     Z
152 enemy/gyro_cannon               pos  4:0   -     P
159 enemy/pantheon_aqua             neg  0:6   >>8   P
165 enemy/volcaire                  neg  0:1   -     -
167 enemy/shelluno                  neg  0:1   >>8   P
171 enemy/beetank                   neg  0:1   -     Z
173 enemy/puffy                     neg  0:1   >>8   Z
177 enemy/hell_bouncer              neg  0:4   -     P
179 enemy/pantheon_aqua_mod_obj     neg  0:1   /256  Z
182 enemy/eye_cannon                neg  0:1   -     -
183 enemy/blizzack_sub              pos  1:0   -     -
184 enemy/capsule_cannon            neg  0:4   -     -
186 enemy/hanumachine_obj           pos  3:0   -     P
188 enemy/mothjiro                  neg  0:1   >>8   Z
191 enemy/hanumachine_necro         pos  1:0   -     -
205 enemy/pantheon_fist             neg  0:1   -     P
208 enemy/cattatank                 neg  0:4   >>8   Z
231 projectile/beetank_shot         neg  0:1   -     -
232 projectile/puffy_bubble         neg  0:1   -     -
234 projectile/tretista             pos  3:1   >>8   -
235 projectile/anubis_rod           pos  2:0   /256  -
237 projectile/cubit                neg  0:3   >>8   -
240 projectile/copy_x_shot_normal   pos  4:0   -     -
241 projectile/copy_x_shot_fire     pos  3:0   -     -
242 projectile/copy_x_shot_elecice  pos  6:0   -     -
243 projectile/copy_x_charge        pos  2:0   -     -
244 projectile/copy_x_reflect_laser pos  2:0   -     -
246 projectile/blizzack_1           pos  1:0   -     -
247 projectile/blizzack_2           pos  7:0   -     -
251 projectile/hanumachine          pos  2:0   /256  -
253 projectile/omega_zero           pos  1:0   /256  -
268 vfx/particle                    pos  6:0   -     -
289 vfx/gyro_cannon                 pos  3:0   -     -
338 vfx/boss_explosion              pos  1:0   /256  -
386 solid/seagulls                  pos  1:0   -     -
407 cyberelf                        pos  1:0   >>8   -
419 cyberelf/shooter_shot           pos  3:0   -     -
```

## 解釈 (まだ仮説)

- ファイルの中で揃い, `Q8_MUL` の側とも対応するので, ほかの 2 つと同じく担当した人の手癖が出ていると見るのが自然
- 同じ owner のファイルは, トレテスタ以外は揃っている (コピーX, ハヌマシーン, ブリザック, アヌビス, キュービット, beetank, puffy, gyro_cannon)
- プレイヤー側 (ゼロ, 武器, エルフ) は `>>8` なのに肯定で, ボスの `>>8` 組 (否定) とは書き方が違う, `>>8` で割り戻す人が 1 人ではないことを示しているのかもしれない
- コピーXは `>>8` と Z ではブレイジンたちと同じ側で, この癖だけ反対の側, 3 つの癖が 1 人の癖のセットとして揃っているわけではない

## 一致の探し方への使い方

NON_MATCH や NAKED の関数で向きの `if/else` を書くときは, まず同じファイルの一致している関数, なければ同じ owner のほかのファイル, それもなければ [owner-habits.md](owner-habits.md) の組から, 肯定と否定のどちらで書くかを決めて試す

## 注意

- 数えたのは, ブロックの中に `{}` がない `if (...) {...} else {...}` だけ, `else if` が続く形, ブロックの中に `if` などがある形, 三項演算子 (`(p->flags & X_FLIP) ? a : b`) は数えていない
- `p->flags` 以外の変数に写したフラグで分けている所 (`bool8 xflip = ...; if (xflip)`) も数えていない
- NON_MATCH と NAKED の関数は数えていない

## 数え直し方

1. MATCHING の関数の中から, 次の形を探す

   ```
   if \((!?)(\(?\(?[a-z]+->flags\)? & X_FLIP\)?)\) \{([^{}]*)\} else \{([^{}]*)\}
   ```

2. 1 箇所ずつ, 条件の `!` を付け外しして 2 つのブロックを入れ替え, その `.o` だけを `make` して逆アセンブルが変わるかを見る, 変わらない所は数えない, 終わったらソースを戻す
3. 残った所で, 片方だけを使うファイルの数を, ラベルを並べ替えたときの分布と比べる
