# 中心 ± N を, −N の所に置いてから 0〜2N の量を足して作る形

中心 ± N の値 (向きで左右に振り分ける位置や速度, 乱数でばらつかせる位置など) を作る所の多くが, 次の手順になっている

1. 中心から −N の所 (片方の端) を書き込み先に置く
2. そこに 0〜2N の量を足す (符号を逆にして, +N の所に置いて 0〜2N を引く所もある)

足す量の決め方はいくつかある

- 向き (X_FLIP / Y_FLIP, 被弾の向き `hitDx`, ゼロとの位置など): `条件 ? N * 2 : 0`
- 0/1 の変数 (`side`, `isRight`, `dir`, `work[n]`, `i` など): `k * PIXEL(2N)`
- 乱数: `RANDOM(gRng) % (2N)` / `RANDOM(gRng) & (2N - 1)`
- 0〜2 の添字: `PIXEL(idx - 1)` (−N, 0, +N の 3 通り)

原典に「中心 ± N」をこの手順で作る共通の書き方 (マクロ) があったのではないかと見ていて, その手がかりを集めるために 2 種類の印を付けている

| 印 | 意味 |
|---|---|
| `// FAKEMATCH(plus-minus-n)` | 2 文 (置く文と足す文) でしか一致しない所, 原典の形はまだ分からない |
| `// IDIOM(plus-minus-n)` | 同じ考え方を自然な 1 文で書いていて一致している所 |
| `// FAKEMATCH(staged-store)` | ±N ではないが, 代入先に途中の値を書いてから書き直す同じ症状の所 (後述) |

```sh
grep -rn "(plus-minus-n)" src             # 両方
grep -rn "FAKEMATCH(plus-minus-n)" src    # 2 文でしか一致しない所
grep -rn "IDIOM(plus-minus-n)" src        # 1 文で一致している所
```

印は, 置く文 (FAKEMATCH) か, その 1 文 (IDIOM) のすぐ上に付けている, 自然な形が見つかって書き直せた所は FAKEMATCH を IDIOM に替える

## FAKEMATCH の所

```c
// FAKEMATCH(plus-minus-n)
VELOCITY(p)->x = -PIXEL(2);                                  // 向き
VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;

// FAKEMATCH(plus-minus-n)
p->pos.x = p->centerX - PIXEL(176);                          // 0/1 の変数
p->pos.x += p->side * PIXEL(352);

// FAKEMATCH(plus-minus-n)
c.y = p->pos.y - PIXEL(46);                                  // 乱数
c.y += RANDOM(gRng) % PIXEL(92);
```

置く値は, 中心の式から N を引いたもの (`hx - PIXEL(20)`) のほか, 速度のように中心が 0 のときは `-N` そのもの (`-PIXEL(2)`), 表の値 (`sGlacierleShoulderOffsets[...][0]` を足してから向きで 2 倍を引く) もある

一時変数に左端を入れてから足す形 (`s32 x = p->pos.x - PIXEL(32); c.x = RANDOM(gRng) % PIXEL(64) + x;`) や, ローカル変数に置いて `if (xflip) x -= ofs * 2;` とする形も, 1 文にすると崩れるので同じ印を付けている

置いた値をそのまま使わず, そこから計算した値を書く所もある (deathtanz.c の Deathtanz_GuillotineDrop など, 先に置くのは片側の目標の x, 最後に書くのは目標までの距離)

```c
// FAKEMATCH(plus-minus-n)
VELOCITY(p)->x = hx - PIXEL(20);
VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(20) * 2 : 0;
VELOCITY(p)->x -= p->pos.x;
```

範囲の端と幅が向きで変わる乱数の所 (pantheon_aqua.c の EnemyPAqua_Mode2, 向きで ±48 ドットを選んでから乱数を足す) も含めている, 範囲が中心からずれていて ±N ではない乱数の所 (wormer.c の Wormer_Die の `pos.x - PIXEL(20)` から幅 48px, lava_river_platform.c の左側だけの 40px, vfx/shrimporin.c と vfx/wormer_dust_cloud.c の y の速度, megamilpa.c の Megamilpa_KickUpDirt の `d.y`) は, 前は同じ印にしていたが, `FAKEMATCH(staged-store)` に付け替えた, ±N の x と同じブロックにある reactor_core.c の `y` (−48〜+16) と pantheon_aqua_mod_obj.c の `c.y` (−32〜0) にも, y の 2 文の上に `FAKEMATCH(staged-store)` を付けて分けた

印は NON_MATCH の下書き (Shrimporin_BurrowSnow, CannonHopper_Mode4, LocomoIF_Death) にも付けている, 自然な形が見つかったとき, 下書きも書き直して `make nonmatch` で確かめられるようにするため, LocomoIF_Death の `d.x = p->pos.x - PIXEL(32)` と `d.y` の 2 組は, 下書きなので 1 文で一致するかを確かめられていない

### 原典の命令

書き込み先がフィールドやアドレスを取られるローカル変数の所では, ROM の命令が次の並びになっている

1. 片方の端の値を書き込み先に書く
2. その値をレジスタにも残す
3. 向きで分岐する, または乱数の剰余を取る (`__umodsi3` を呼ぶ)
4. 残した値に 0〜2N を足して (引いて), 書き込み先にもう一度書く

1 の書き込みは 4 で必ず上書きされるので, 結果には効かない (死んだ書き込み), C の代入は右辺を計算し終えてから 1 回だけ書くので, この書き込みは書き込み先を知らない式 (`F = XXX(...)` の 1 文) からは出てこない

剰余が 2 の冪で `&` になる所や, 書き込み先がレジスタに置かれるローカル変数の所では, 1 の書き込みは命令に出ないが, それでも 1 文にすると崩れる所がある (lava_geyser.c, tretista.c の `dx`, reactor_core.c の `x` など), 崩れる理由はまだ確かめていない

### 書き方の制約

向きで選ぶ所について, これまでに分かったこと

- 2 文目は, ずれの 2 倍か 0 を選んで足す (引く) 形 (`F += X ? ずれ * 2 : 0;`) で全箇所が一致する, フィールドを読み直して選ぶ形 (`F = X ? F + ずれ * 2 : F;`) でも一致する
- 1 の置く文は, 選ぶ処理の直前の独立した文でないといけない, 一時変数を先に書く形 (`dx = L; F = dx;`) や, 行の入れ替えは崩れる
- 1 と 2 は別々に評価された値でないといけない, 1 つの変数を使い回す形 (`F = dx = L;` や, 引数を上書きするインライン関数) はレジスタのコピーが消えて崩れる
- 右向きの値を定数で書く (`F = X ? PIXEL(2) : F`) と, 右向きの定数を先に入れる並びになって崩れる, 基準から作り直す (`F = X ? base - ofs : F`) と 44 関数で崩れる
- 符号反転 (`F = X ? -F : F` / `F *= -1`) は, `movs` 1 つで作れない値では `negs` になって崩れる, 中心を基準に折り返す `F - F * 2` も代数的に `-F` にまとめられて崩れる

1 で書いた値は定数だとコンパイラに分かっているので, `値 + ずれ * 2` は畳み込まれ, 元の命令のように反対側の値が別の定数 (`movs` / `lsls`) として出てくる

### マクロにする試し

書き込み先を受け取るマクロ (`SET_OFS(dst, base, ofs, cond)` など) にすると向きの所は全箇所で一致するが, 呼び出し側に値の関係が読めない形が残る (`VELOCITY(p)->x = -PIXEL(2); MACRO(p, VELOCITY(p)->x, PIXEL(2));`, `d.x = 0; MACRO(d.x, ...)`) ので採らない

ほかに試して崩れた形: 左右の値を渡す `SET_LR(dst, cond, l, r)` (位置の所で 17 関数), 書き込み先のアドレスを渡すマクロ (ローカルの `c` に書く 3 関数), インライン関数 (50 関数), 値を返す `JITTER` の 1 文 (乱数の所)

## IDIOM の所

```c
// IDIOM(plus-minus-n)
VELOCITY(p)->x = p->work[2] * PIXEL(2) - PIXEL(1);           // 0/1 の変数

// IDIOM(plus-minus-n)
x = p->pos.x - PIXEL(7) + dir * PIXEL(14);                   // 0/1 の変数, ローカル変数に書く

// IDIOM(plus-minus-n)
CreateWormerDustCloud(p->pos.x + JITTER(gRng, PIXEL(12)), p->floorY, p->palID);   // 乱数

// IDIOM(plus-minus-n)
c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);                      // 乱数, 整数のピクセル

// IDIOM(plus-minus-n)
VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);   // 添字と乱数

// IDIOM(plus-minus-n)
p->phase += p->side * 6 - 3;                                 // 角度
```

ほかに, 符号を作って掛ける `(k * 2 - 1) * N` (phantom.c, projectile/omega_zero.c, pantheon_fist.c) や, 補間 `t * PIXEL(160) / 192 - PIXEL(80)` (platform_missile_factory.c) にも付けている

## 分かったこと

### 同じ決め方でも 1 文の所と 2 文の所がある

0/1 の変数で選ぶ所は, 1 文 (`k * PIXEL(2N) - PIXEL(N)`) の所も 2 文の所もある, 同じファイルで分かれている所もある

```c
// IDIOM(plus-minus-n)
VELOCITY(p)->x = p->work[1] * PIXEL(4) - PIXEL(2);          // crossbyne.c:397

// FAKEMATCH(plus-minus-n)
VELOCITY(p)->x = -PIXEL(1.375);                              // crossbyne.c:429
VELOCITY(p)->x += (p->work[1] & 1) * PIXEL(2.75);
// IDIOM(plus-minus-n)
VELOCITY(p)->y = -PIXEL(1.375) + ((p->work[1] >> 1) & 1) * PIXEL(2.75);   // 隣の y は 1 文で一致する
```

2 文を 1 文にまとめて試すと, 書き込み先がローカル変数の所 (baby_elf.c の `dx` 2 つ, cannon_hopper.c の `x` 4 つ, pantheon_aqua_mod.c の `x`) は一致し, フィールドやアドレスを取られるローカル変数の所はどれも崩れた, crossbyne.c の 429 行と 431 行は同じフィールドの x と y なのに分かれる

1 つのマクロに渡すもの (定数か変数か, 選ぶ値の作り方) の違いで 1 文と 2 文に分かれていないかを確かめる材料になる

### ±0 を書いている所 (マクロの残骸の手がかり)

ボスの Death1 の 5 関数 (blazin.c, volteel.c, hellbat.c, tretista.c, cubit.c) は, 爆発を出す位置を向きで分けているが, x のずれが 0 になっている

```c
// FAKEMATCH(plus-minus-n)
c.x = p->pos.x;
c.y = p->pos.y;
if (!(p->flags & X_FLIP)) {
  c.x -= PIXEL(0);
  c.y -= PIXEL(32);
} else {
  c.x += PIXEL(0);
  c.y -= PIXEL(32);
}
```

人が手で ±0 を書くとは考えにくいので, 「向きで x のずれを反転して足す」マクロに 0 を渡した残骸ではないかと見ている, y は両側で同じなので, x だけが向きで反転するマクロに見える, 命令でも `c.y = p->pos.y` を先に書いてから, 向きの分岐のあとで書き直している

### 乱数の N を向き以外の値で反転する所

vfx/anubis.c の AnubisVFX_UpdateZombieSpinParts は, N を置いてから 0 か 2N を引く形そのもので, N が乱数 (1〜3), 選ぶ値が `(work[2] / 3) ^ 1` になっている

```c
// FAKEMATCH(plus-minus-n)
UNK_COORD(p)->x = RANDOM(gRng) % 3 + 1;
UNK_COORD(p)->x -= UNK_COORD(p)->x * (((p->work[2] / 3) ^ 1) << 1);
```

### 同じ症状だが ±N ではない所 (`FAKEMATCH(staged-store)`)

代入先に途中の値を書いてから書き直す並びは, ±N 以外にもある, 原典が計算を代入先の上で段階的に書く書き方 (かそういうマクロ) を広く使っていた手がかりになる, これらには `// FAKEMATCH(staged-store)` の印を付けた (114 か所, 続いている x と y の組には 1 つ)

```sh
grep -rn "FAKEMATCH(staged-store)" src
```

| 形 | 例 |
|---|---|
| 中心を置いてから SIN / COS や Q8_MUL のずれを足す | `p->pos.y = UNK_COORD(p)->x; p->pos.y += Q8_MUL(SIN(p->work[2]), PIXEL(2.5));` (player/minigame/leviathan.c) |
| 長さで割ってから速さを掛ける | `VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len; ...; VELOCITY(p)->x *= 6;` |
| 差を置いてから割る | `VELOCITY(p)->x = target - UNK_COORD(p)->x; VELOCITY(p)->x /= 16;` (baby_elf.c, carry_arm.c, hell_bouncer.c, lava_geyser.c) |
| 中心を置いてから SIN / COS のずれを引く | `p->pos.x = (p->origin).x; p->pos.x -= SIN(p->phase >> 8) * 45;` (flopper.c, spearook.c, glacierle_arm.c) |
| 長さで割ってから `Q8_MUL` で速さを掛ける | `v = (v << 8) / n; ...; v = Q8_MUL(v, PIXEL(5.5));` (childre.c, deathtanz.c, glacierle.c, shrimpolin.c, mellnet.c) |
| 位置を写してから表の値を足す | `p->pos.x = x; p->pos.x += c[i].x;` (crossbyne.c, cubit.c, glacierle.c, deathtanz_rock.c) |
| ±N を作ってから速さを掛ける | `v = PIXEL(1.5) - p->work[2] * PIXEL(3); v = Q8_MUL(v, ...);` (vfx/shellcrawler.c) |
| 位置を画面の区画の端か中心に合わせる | `p->pos.x = p->pos.x >> 8; p->pos.x = (p->pos.x / 240) * PIXEL(240) + PIXEL(120);` (後述) |
| 範囲の端を置いてから乱数を足す (引く), 中心がずれていて ±N ではない | `VELOCITY(p)->x = -PIXEL(2); VELOCITY(p)->x -= RANDOM(gRng) & 0x1FF;` (childre.c, pantheon_aqua.c, projectile/deathtanz.c, lava_geyser.c, vfx/anubis.c, vfx/shrimporin.c) |

付けた所は, 1 文にまとめて `make compare` で試し, 崩れたものだけ (試した 80 組はすべて崩れた), 分岐や呼び出しを挟まない所 (`c.x = p->pos.x; c.x += COS(angle) * 12;` など) やローカル変数の所 (`dy = ...; dy /= 32;`) も崩れた, NON_MATCH の下書きの中の所は `make compare` で試せないので, 原典の命令に途中の値を書く `str` が 2 回ある所 (BabyElf_FlyFigureEight, BabyElf_DoubleTyphoon, GlacierleArm_Stretch, MegamilpaNode_Mode1, PantheonAquaModObj_Mode3, StructuralSteel_UpdateBeam, Mellnet_Mode6) だけに付けた, BabyElf_ReturnHome の `dy = ...; dy /= 12;` はローカル変数で原典の命令からは確かめられないので付けていない

表の下の 4 つの形は後から探して足した, 1 組ずつ 1 文にして `make compare` で崩れることを確かめ, 命令の差を見て, 原典に途中の値を書き込み先に書く `str` が残っていること (割ってから掛ける形は, x と y を両方割ってから両方に掛ける順) を確かめてから印を付けた, NON_MATCH の下書きの中の GlacierleArm_UpdateRope は原典の命令の `str` で確かめた, spearook.c の 2 か所の y と flopper.c の x は, 続いている組の既存の印 1 つでまとめている

#### 画面の区画に合わせる計算

ボスの初期化などで, 位置を 240x160 ドットの区画の端や中心に合わせる計算が, どれも `>> 8` したピクセルの値をいったん代入先に書いてから, 区画の大きさで割って掛け直す 2 文になっている

```c
// FAKEMATCH(staged-store)
p->pos.x = p->pos.x >> 8;
p->pos.x = (p->pos.x / 240) * PIXEL(240) + PIXEL(120);
p->pos.y = p->pos.y >> 8;
p->pos.y = (p->pos.y / 160) * PIXEL(160) + PIXEL(80);
```

anubis.c, bee_server.c, deathtanz.c, locomo_if.c, megamilpa.c, omega_zero.c, pantheon_aqua_mod.c, wormer.c, projectile/deathtanz.c, enemy/pantheon_aqua_mod_obj.c (`p->pos.x >>= 8;` の形が 2 か所) の 11 ブロックに印を付けた, 1 文 (`((p->pos.x >> 8) / 240) * PIXEL(240) + PIXEL(120)`) にすると, どれも `>> 8` した値を書く `str` が 1 つ消えるだけで, ほかの命令は同じ (間に `__divsi3` の呼び出しがあるので先の書き込みが残る), omega_zero.c の OmegaZero_Init は NON_MATCH の下書きの中なので, 原典の命令の `str` で確かめた

同じ計算を 1 文で書いて一致している所もある: baby_elf.c の BabyElf_Init (`((p->pos.x >> 8) / 240) * PIXEL(240) - PIXEL(8)`), childre.c と childre_obj.c (`(p->pos.x / PIXEL(240)) * PIXEL(240) + PIXEL(120)`, `>> 8` せずに PIXEL(240) で割る), phantom.c (`x = (x / PIXEL(240)) * PIXEL(240);`), 同じ計算でも 1 文の所と 2 文の所に分かれるのは ±N と同じ

#### 乱数で範囲の端を置く所

範囲の端を置いてから乱数を足す (引く) 並びのうち, 中心から左右に同じ幅でばらつかない所 (`-PIXEL(2) - (0〜2px)`, `-0x55 - (0〜255)`, `baseX - PIXEL(2) + (0〜2px)` など) は ±N ではないので, `FAKEMATCH(staged-store)` を付けた (11 ブロック), 1 文にすると, どれも原典では範囲の端 (か中心) を作る命令が乱数の計算より先に来ていて, vfx/shrimporin.c の CreateShrimporinShards はその値を書く `str` も残る, 1 文ではそれが乱数の後に移る

最初の 74 か所 (80 組) も, あとから 1 組ずつ 1 文にして命令の差を見直した, 77 組は原典に途中の値を書く `str` が残るか, 途中の値を先に作る順 (割ってから掛ける所は x と y を両方割ってから掛ける順) になっていた, 3 か所は症状ではなかったので印を外した, どれも最初の探し方が 2 文の間の制御構造を見ずに 3 行以内の組を拾っていたため

- baby_elf.c の BabyElf_FlyAway: `p->pos.x = UNK_COORD(p)->x;` のあとの `+= SIN(...)` は, 合図があるときだけ揺らす `if` の中
- cyberelf/sea_otter.c: 代入は `if` 側, 足し算は `else` 側で, 別の道筋
- gallisni.c の Gallisni_Mode6: `p->pos.x = UNK_COORD(p)->x;` のあと, `if` / `else` で `+= SIN(...) * 12` と `-= SIN(...) * 12` を分けている, 向きで ±N を if / else に分けて書く形 (下の未印の所の仲間)

snakecord.c の 2 か所 (SnakecordVFX_UpdateSpark, SnakecordVFX_UpdateSparkBurst) は, 2 文の間に `angle = owner->angle;` があり, 最初の試しは 1 文を 1 文目の位置に置いていて意味が変わっていた, 2 文目の位置にまとめて試し直しても崩れ, 中心を先に書く `str` が残ることを確かめた

回転 (`c.x = Q8_MUL(dx, COS(a)); c.x += Q8_MUL(-SIN(a), dy);`, spearook.c や baby_elf.c) も同じ並びだが, 2 つの積の和で「中心にずれを足す」形ではないので, 探す対象から外していて印もない

それぞれの代表を 1 文にまとめて試した結果, 試せた 8 か所はどれも崩れた, 中心を置いて足す 3 か所は命令の差を確かめた, どれも違いは先に中心を書く `str` が 1 つ消えることと, そのために中心を読むレジスタや読む位置が変わることだけで, 関数のほかの部分は同じだった, なので周りの書き方ではなく, 先に書く文そのものが原典にあったことになる (±N の 2 文と同じ症状)

割ってから掛ける 3 か所 (Gallisni_Mode7, Deathlock_Mode6, Shotloid_Mode7) も命令の差を確かめた, 3 つとも同じで, 原典は x を割って書き, y を割り, そのあとで x と y に 6 を掛けて書いている, 1 文にすると x の割った値を書く `str` が消えるのに加えて, x に 6 を掛ける命令が y を割る前に移る, なので原典は「x と y を両方割ってから, 両方に掛ける」順に書いていたことになる, 意味では「長さで割って向きだけのベクトルにしてから, 速さ 6 を掛ける」の 2 段で, ±N のように 1 つの値を作る途中を書いているのではなく, 段ごとに意味のある別々の処理に見える, y の割った値を書く命令が無いのは, y を割ってから掛けるまでの間に呼び出しが無いので消えただけ

差を置いてから割る 2 か所 (BabyElf_FlyAway の `/ 60` と `/ 16`) も, 1 文にしたときの違いは差を先に書く `str` が 1 つ消えることだけで, ほかは同じだった, 同じ関数の y (`/ 50`, `/ 30`) も同じく差を先に書いてから割っている

PantheonAquaModObj_Mode3 は `make nonmatch` で下書きと 1 文を比べた, 下書きがもともと一致していないのでレジスタの違いが混ざるが, 原典の命令には x にも y にも中心を先に書く `str` があり, 1 文にするとそれが消える

まとめると, ±N 以外の 3 系統も, 崩れた原因は周りの書き方ではなく, 原典が途中の値を代入先に書いていたことだった, ただし割ってから掛ける所は「割る」と「掛ける」が x と y で別々にまとめられた順になっていて, 1 つの値を作る途中というより, 意味の違う 2 段を順に書いた形に見える

| 形 | 試した所 | 1 文 | 結果 |
|---|---|---|---|
| 中心を置いて足す | player/minigame/leviathan.c (LeviathanMini_Mode0) | `p->pos.y = UNK_COORD(p)->x + Q8_MUL(SIN(p->work[2]), PIXEL(2.5));` | 崩れる |
| 〃 | projectile/anubis_rod.c (AnubisRod_Orbit) | `p->pos.x = q->pos.x + Q8_MUL(SIN(angle >> 8), -PIXEL(24));` | 崩れる |
| 〃 | enemy/pantheon_aqua_mod_obj.c (PantheonAquaModObj_Mode4) | `p->pos.x = hand->pos.x + dx * p->work[2] / 6;` | 崩れる |
| 〃 | enemy/pantheon_aqua_mod_obj.c (PantheonAquaModObj_Mode3) | `p->pos.x = sign->pos.x + Q8_MUL(len, cos);` | NON_MATCH の下書きなので `make compare` では試せない, 原典の命令には中心を先に書く `str` (x と y の両方) がある |
| 割ってから掛ける | enemy/gallisni.c, enemy/deathlock.c, enemy/shotloid.c | `VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len * 6;` (y も同じ) | 3 つとも崩れる |
| 差を置いてから割る | boss/baby_elf.c (BabyElf_FlyAway) | `VELOCITY(p)->x = (target - UNK_COORD(p)->x) / 16;`, `(target - p->pos.x) / 60` | 2 つとも崩れる |

向きで ±N を if / else に分けて書いている所 (`if (!(p->flags & X_FLIP)) { v -= PIXEL(n); } else { v += PIXEL(n); }`) も 10 か所ほどあり, まだ印を付けていない

### 2N の書き方

向きの所は `N * 2`, 変数を掛ける所は `PIXEL(2N)` と計算済みの定数で書いている, 原典でも書き方が違ったのか, 書き写すときに揃わなかっただけかは分からない

### 書き手の組

向きの所は [owner-habits.md](owner-habits.md) の B の組 (`/256`, ゼロとの比較は P, X_FLIP の if は肯定) のファイルに多い, 組の分からない volcaire が 1 つ, IS_BEHIND を使うファイルの多く (anubis, childre, deathtanz, glacierle, heavy_cannon_ball, mettaur, shellcrawler, shotloid) にもこの形がある

印の全部を owner ごとに数え, 固定小数点の割り戻しの側 ([q8-mul-by-owner.md](q8-mul-by-owner.md), マクロを使うファイルの側を同じ owner のファイルに広げた) で分けると, はっきり分かれる (2026-12-08 の数)

| 割り戻し | owner 数 | FAKEMATCH(plus-minus-n) | IDIOM(plus-minus-n) | FAKEMATCH(staged-store) |
|---|---|---|---|---|
| `/256` (組 B の側) | 22 | 108 | 74 | 62 |
| `>>8` (組 A の側) | 16 | 8 | 63 | 5 |
| 手がかりなし | 47 | 34 | 55 | 47 |

- `>>8` の側の FAKEMATCH(plus-minus-n) 8 か所は, 組 A のボス 5 体の Death1 の `c.x ±= PIXEL(0)` (同じひな形) が 5, vfx/tretista.c が 1, pantheon_aqua.c の向きの if / else が 2
- owner で数えると, `/256` の側は 22 のうち 18 が ±N を 2 文で書く所を持ち, `>>8` の側は Death1 のひな形を除くと 16 のうち 2 だけ (Fisher p ≈ 4×10⁻⁵)
- 組 A の owner (sharkseal_x, mothjiro, claveker など) は, ±N を `JITTER` などの 1 文で書いて一致していて, 2 文の所は Death1 のひな形のほかにほぼ無い, 組 B の owner (glacierle, childre, omega_zero, deathtanz, shotloid など) は 2 文の ±N も staged-store も多い
- 食い違う owner でも, `/256` の側の anubis と pantheon_aqua_mod は 2 文が多く, `>>8` の側の pantheon_aqua, shelluno, omega1g はほぼ 1 文

ここからの見方 (まだ仮説): 代入先に途中の値を書いてから書き直す書き方は, 書き手全員のものではなく, `/256` の側 (組 B) の書き手に強く寄っている, 組 A の書き手は同じ ±N を 1 文で書いていたと見るのが素直で, そうなら ±N の FAKEMATCH は共通のマクロの跡というより組 B の書き手の書き方なのかもしれない, 組 A のボスにそろって出る Death1 の ±PIXEL(0) は, 個人の書き方ではなくひな形から来たものと見ると, この偏りとも矛盾しない

注意: owner のまとめ方はファイル名からの推測, 手がかりなしの owner が 47 あって印の 3 割ほどは組が分からない, 印の数はファイルの大きさや乱数・向きを使う量にも左右されるので, 印の数より owner で比べた方が確か

#### 分岐の向きで手書きかマクロかを見分けられるか

マクロなら誰が使っても分岐の向き (X_FLIP を肯定で調べるか否定で調べるか) は揃い, 手書きなら書き手の組の癖 ([xflip-if-polarity.md](xflip-if-polarity.md), 組 A は否定, 組 B は肯定) どおりに分かれるはず, と考えて調べた

- 三項演算子の向きの ±N (`v += (p->flags & X_FLIP) ? N * 2 : 0;` の形, 59 か所) は, 1 か所ずつ `!(p->flags & X_FLIP) ? 0 : N * 2` に入れ替えて `.o` を作り直しても, 59 か所とも命令が 1 つも変わらなかった, この形では分岐の向きが命令に残らないので, 書き手もマクロかどうかも読み取れない, 2 文の ±N の多く (組 B の側) はこの形
- if / else で向きの ±N を書いている所 (`if (X_FLIP) { v += N; } else { v -= N; }` の形, 約 70 か所) は分岐の向きが命令に出る, 否定で書くのは blazin, volteel, hellbat, cubit, tretista, beetank, mothjiro, shelluno, pantheon_aqua, projectile/cubit (組 A の側), 肯定で書くのは hanumachine, deathtanz, cannon_hopper, copy_x の弾, blizzack, ゼロ・武器・vfx/player (組 B の側とプレイヤー側), projectile/tretista はファイルの中で混ざる, Death1 の ±PIXEL(0) (組 A のボス 5 体) もどれも否定

なので, if / else の形の ±N は書き手ごとの癖で書かれていて, 共通の 1 つのマクロとは合わない, 組 A の人は ±N を if / else (否定) か `JITTER` の 1 文で, 組 B の人は if / else (肯定) か置いてから三項演算子で足す 2 文で書いていて, 2 文の形は組 B の側にだけ出る, ただし 2 文の形が手書きかマクロかは, 分岐の向きからは決められない

### ゼロ 1, 2, 4 の ROM

同じ症状はシリーズのどの作品にもあるが, 向きの判定あたりの割合はゼロ 1 が 6.3%, ゼロ 2 が 3.0%, ゼロ 3 が 11.1%, ゼロ 4 が 1.8% と作品で大きく違い, ゼロ 4 ではコードの一か所に固まっている

### 向きの所の左右の値の意味

左向き (反転なし) の値は, どれも「左を向いているときの前後」で書かれている, OBJ の絵は反転なしで左向き (ゼロの絵も同じ), X_FLIP が立つと右向き

- 前へ進む速度 (左向きなら負): 大半の `VELOCITY(p)->x`
- 後ろへ下がる速度 (左向きなら正): anubis, childre の ScrewIceEnd, pantheon_zombie
- 自分の前に出す位置 (左向きなら `x - n`): deathtanz の鎌の煙, eye_cannon の弾など
- 自分の後ろに置く位置 (左向きなら `base + n`): glacierle の吸盤, childre の SplitMineStart
- Y 版: cannon_hopper が天井に逆さまに張り付いているときの上下

eye_cannon.c の EyeCannon_Mode3 の 2 つ目は左右が対称でなく (`x - PIXEL(1)` と `x`), 2 文目は `c.x + PIXEL(1)` で一致する

### 選び方そのものは自然な書き方で合っている

shellcrawler.c の Shellcrawler_Mode6 では, 同じ関数の隣り合った 2 つの「向きで値を決める」所のうち, 1 つは三項演算子 1 文で一致し, もう 1 つが 2 文になっている

```c
VELOCITY(p)->x = (p->flags & X_FLIP) ? -1 : 1;   // 三項演算子 1 文で一致
// FAKEMATCH(plus-minus-n)
UNK_COORD(p)->x = 16;
UNK_COORD(p)->x -= (p->flags & X_FLIP) ? 16 * 2 : 0;
```

asm では, 向きは 1 回だけ調べて両方で使っていて, 値を選んで書く部分はどちらも同じ形, 違うのは 2 つ目の前に `str` (16 を書く) が 1 つあることだけ, なので選び方の書き方ではなく, 原典のソースに「選ぶ前に値を書く」文が別にあったと考えられる

### 中心を写し, −N して, 0〜2N を足す 3 文の所

projectile/anubis_rod.c の AnubisRod_SplashSand は, 書き込み先がローカル変数なのに 3 文でしか一致しない

```c
// FAKEMATCH(plus-minus-n)
s32 x = p->pos.x;
s32 y;
x -= PIXEL(16);
x += (RANDOM(gRng) & 0x1FFF);
```

`s32 x = p->pos.x - PIXEL(16);` の 2 文も, `+ (RANDOM(gRng) & 0x1FFF)` までの 1 文も崩れる, 原典は中心を x のレジスタに読み込んでから, そのレジスタに −N を足していて (`ldr r4, [r5, #0x54]; adds r4, r4, r0`), 2 文にすると中心を別のレジスタに読んでから足した結果を x に入れる形になる, メモリへの先の書き込みはないが, 「中心をまず書き込み先に置く」ことがレジスタの上に残っている, Death1 の ±0 と同じく, 中心を写してから ±N する並びになっている

### +N を置いて 0/1 × 2N を引く所

符号を逆にして, +N を置いてから 0/1 の変数 × 2N を引く形 (`v = PIXEL(1); v -= n * PIXEL(2);`) は, 後から探して 33 か所に `FAKEMATCH(plus-minus-n)` を付けた, 0/1 の変数は `attackedFromRight`, `isRight`, `toLeft`, `side`, `shuffleSide`, 生成時に 0 か 1 を入れる `work[n]` で, どれも値の出どころを確かめた, 符号を掛ける `v = 192; v *= 1 - k * 2;` (megamilpa.c, megamilpa_node.c) と, 中心を置いてから `(16 - side * 32) * PIXEL(1)` を足す BossPhantom_ClonesShuffleOut も含む

```c
// FAKEMATCH(plus-minus-n)
VELOCITY(q)->x = PIXEL(1);
VELOCITY(q)->x -= n * PIXEL(2);   // Anubis, Childre, Deathtanz, Glacierle の Death1 の同じ所
// FAKEMATCH(plus-minus-n)
c.x = PIXEL(0.375);
c.x -= isRight * PIXEL(0.75);     // 雑魚の Death1 で油を飛ばす所, 8 か所
```

どれも 1 文 (`PIXEL(1) - n * PIXEL(2)`) にして `make compare` で崩れることを確かめ, 1 か所ずつ命令の差を見た, 原典はどれも +N (か中心) を先に作ってから 0/1 × 2N を作って引いている, 14 か所は +N を書き込み先に書く `str` が残り, 残りは +N の定数を作る命令が先に来る順の違いだけ (間に呼び出しや分岐が無く, 先の書き込みは消えている), crossbyne.c の Crossbyne_Death1 と megamilpa_node.c の MegamilpaNode_Mode1 は NON_MATCH の下書きの中なので, 原典の命令に +N を先に書く `str` があることで確かめた

baby_elf.c の BabyElf_SparkReturn の y (`p->pos.y = p->roomBottom + PIXEL(48); p->pos.y -= p->side * PIXEL(256);`, 中心は `roomBottom - PIXEL(80)` で ±128) も同じ形で崩れるが, 直前の x の 2 文と続いているので, x に付けた印 1 つでまとめている

### 中心を先に書く所 (印なし)

範囲の端ではなく中心そのものを先に書いてから ±N を足す所 (enemy/carrybee_g.c の CarrybeeG_Die, boss/omega_zx.c の OmegaZX_Death1) も, 命令は同じ並びになる

```c
c.x = p->pos.x;
c.y = p->pos.y;
// IDIOM(plus-minus-n)
c.x += JITTER(gRng, PIXEL(40));
```

位置を写してからばらつかせる素直な書き方なので, 写す文には印を付けていない (`c = p->pos;` の構造体の代入や 1 文の `c.x = p->pos.x + JITTER(...)` は崩れる)

## 箇所の探し方と漏れ

- C 側は, 同じ書き込み先への「置く文」と「足す文」の組 (最初は −N を置いて足す向きだけを探していて, +N を置いて引く向きは後から拾った) と, 1 文の中で −N と 2N (`* 2`, `% 2N`, `& (2N - 1)`, `* PIXEL(2N)`) が揃う式を探した, 中心が N の形 (`(RANDOM(gRng) & 0x7F) + 64` のように N 以上 3N 未満を作る所) は, ±N の意図か分からないので印を付けていない
- 命令側は, 向きの所を「フィールドへの `str`, その値のレジスタへのコピーか読み直し, 条件分岐, 合流点以降での同じ場所への `str`」, 乱数の所を「`str`, 間に別の呼び出しを挟まない剰余の呼び出し, すぐ後の同じ場所への `str`」で ROM 全体の逆アセンブルから探した
- 逆アセンブルの中の `_08040E6C` のようなラベルは関数の続きとして扱わないと, ラベルをまたぐ並びを落とす, 書き込み先のレジスタが 1 と 4 で違う形 (`[sp, #8]` と `[r9, #4]` のように同じ場所を別のレジスタで指す形) も落ちる, Shellcrawler_Mode6 と MettaurSwim_Mode3 の 1 箇所は命令の形が違って拾えなかったので, 同じ形の箇所が残っているかもしれない

## まだ分からないこと

- 原典が本当に「置いてから足す」2 文だったか, マクロだったか
- 同じ決め方 (0/1 の変数) なのに 1 文の所と 2 文の所に分かれる理由 (書き手の組で大きく分かれることは分かった, 上の「書き手の組」)
- 書き込み先がローカル変数で, 先に書く命令が出ない所でも 1 文にすると崩れる理由
- [IS_BEHIND](../../include/entity_macros.h) の呼び出し側に残る一時変数の謎 ([is-behind-temp.md](is-behind-temp.md)) とつながるか
