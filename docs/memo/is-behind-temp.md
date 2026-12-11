# IS_BEHIND に渡す向きを一時変数に受けないと一致しない

[IS_BEHIND](../../include/entity_macros.h) (side が enti の後ろ側か) を呼ぶ所のうち, side に渡す値を一度ローカル変数に受けてから渡さないと一致しない所がある, IS_BEHIND を使わず, 一時変数と向きの if / else で同じ判定を書いてある所もある

```c
s8 zeroIsLeft;
...
// FAKEMATCH(is-behind-temp): ゼロが前にいるか
zeroIsLeft = (p->pos).x > pZero2->pos.x;
if (IS_BEHIND(p, zeroIsLeft)) {
```

変数はほかで使われていないので, 素直に書けば `IS_BEHIND(p, (p->pos).x > pZero2->pos.x)` になるが, そう書くと命令が変わる, まだ自然な形は見つかっていない

## 箇所

該当する所には, 一時変数に値を入れる行のすぐ上に `// FAKEMATCH(is-behind-temp): その箇所が知りたいこと` を付けてある, 箇所と数は次で出す

```sh
grep -rn "FAKEMATCH(is-behind-temp)" src
```

MATCHING の関数では, 一時変数を外すと一致しなくなることを確かめた所に付けている

NON_MATCH の下書きにも付けている, 自然な形が見つかったとき, その形で下書きも書き直して `make nonmatch` で確かめられるようにするため, 付けているのは asm で値を向きの判定の前に 1 回だけ作っている所で, 下書きを一時変数に受ける形にすると `make nonmatch` の差が縮んだ (Deathtanz_PrepareJump は 52 行から 26 行, LemminglesNest_Mode0 は 37 行から 10 行)

Deathtanz_RockBreaker の `zeroIsRight` は IS_BEHIND の前の条件でも使う変数なので, この症状には当たらず, 印もない, この関数の向きの判定は元の命令では両側とも 0 と比べていて, `!IS_BEHIND(p, zeroIsRight)` ではなく `(p->flags & X_FLIP) ? zeroIsRight : !zeroIsRight` (ゼロの方を向いているか) と真偽で書くと合う

IS_BEHIND を使わずに書いてある所にも付けている (Childre_Idle, Childre_Missile, Childre_HopStart, Glacierle_Neutral, Childre_Hop の 2 箇所, NON_MATCH の Lemmingles_Mode1)

```c
// FAKEMATCH(is-behind-temp): ゼロが後ろにいるか
isZeroRight = p->pos.x < pZero2->pos.x;
if (p->flags & X_FLIP) {
  if (!isZeroRight) goto _MODE2;
} else if (isZeroRight) {
_MODE2:
  ...
```

これらは C の書き方を手がかりにした grep では拾えないので, 命令の並び (向きのビットの判定 `ldrb [rB, #10]` / `ands` / 条件分岐 の直後と飛び先で, 同じレジスタを即値と比べている所) で ROM 全体の逆アセンブルを探して見つけた, この探し方は prestore と同じく, `_08040E6C` のようなラベルを関数の続きとして扱わないとラベルをまたぐ並びを落とす

Childre_Idle と Childre_Missile の `isPlayerRight` は, 実際にはゼロが左にいるとき真になる (`pZero2->pos.x - (p->pos).x < 0`)

自然な形で書けるようになった所は, 印も消す

## 分かったこと

### IS_BEHIND が実際に判定していること

IS_BEHIND(p, s) は「s (1 = 右) が, 向いている方向と違うか」なので, s に何を渡すかで箇所ごとに意味が変わる, 印の後ろにはその箇所の実際の意味を書いてある

- 相手 (ゼロ, home, 最後に攻撃してきたもの) が右にいるかを渡す所: 相手が後ろにいるか
- 相手が左にいるか (自分が相手より右か) を渡す所: 相手が前にいるか (Deathtanz_FaceZero など)
- 相手 (ゼロ) が右を向いているかを渡す所: 相手が自分と逆を向いているか (LemminglesNest_Mode0)
- 動く向きを渡す所: 右へ動いているかなら後ろへ動いているか (Shotloid), 左へ動いているかなら前へ動いているか (Shellcrawler)

素直に書けば, どこも相手の x (や動く向き) と自分の向きを比べるだけ

### 一時変数に受ける値

- x 座標どうしの比較の結果: ゼロや home が右か左か, 動く量や速度が正か負か (`s8` で受ける)
- ほかの Entity の X_FLIP: ゼロが右を向いているか (LemminglesNest_Mode0 の下書き, `bool8` で受ける)
- フィールドの値をそのまま: `p->attackedFromRight`, `p->attackedFromRight` など, OnHit で x を比べて覚えた「最後に攻撃してきたものが右にいたか」(`u8` / `bool8` で受ける)

HeavyCannonBall_Mode0 で一時変数を外して IS_BEHIND に直接渡すと, 元の命令は attackedFromRight を向きの判定の前に 1 回だけ読むのに, IS_BEHIND の右向き・左向きの枝でそれぞれ読み直す形になる

### 命令の形

どの箇所も, side を向きの判定の前に 1 回だけ 0 / 1 の値として作り, 向きの分岐のそれぞれの側でその値を 0 / 1 と比べている, side の作り方は 4 通りある

| 作り方 | 元の命令 | 箇所 |
|---|---|---|
| フィールドを 1 回読む | `ldrb r3, [r0]` (`attackedFromRight`) | Death1 の 4 つ, HeavyCannonBall_Mode0 |
| 比較を分岐で 0 / 1 にする | `movs r3, #0` → `cmp` → `movs r3, #1` | Deathtanz_FaceZero / PrepareJump, HeavyCannon_Shoot, Shotloid_Mode1 / 2 / 8, Glacierle_Neutral, Childre_Hop, Lemmingles_Mode1 |
| 符号ビットを取り出す | `lsrs r2, rX, #31` (`x < 0`) | Shellcrawler_Mode0, MettaurSwim_Mode1 / 3, Childre_Idle, Childre_Missile |
| ほかの Entity の向きのビット | `lsrs #4` / `ands` | LemminglesNest_Mode0 |

式を直接渡すと, どの作り方でも向きの分岐のそれぞれの側で side を作り直す形になる (フィールドを読み直す, 比較をやり直す, 読み直して 0 と比べる)

### 試して崩れた形

- 向きを値にして比べる `FACING_DIR(p) != (式)` (`FACING_DIR` は `X_FLIP ? DIR_RIGHT : DIR_LEFT`): `? 1 : 0` がフラグのビットを取り出す計算 (`lsrs` / `ands`) にまとめられて分岐にならない, 13 関数で崩れる
- IS_BEHIND の中で side を一時変数に受ける (文の式, 型は `int` / `u8` / `s8`): 文の式の値をいったん 0 / 1 に作ってから判定するので `eors` などが増える, 13 関数で崩れる
- 式を直接渡す (x 座標どうしを直接比べる素直な形と同じ展開): 13 関数で崩れる

### 変数を使う理由のある所

Childre_HopStart は side を 2 段で作っていて, 変数を使う理由がはっきりある, この書き手は side をいったん変数に入れてから向きと比べる書き方をしていた, と見ることもできる

```c
// FAKEMATCH(is-behind-temp): 跳ぶ向きが後ろか
side = p->work[2];
if (pZero2->pos.x - (p->pos).x > 0) side ^= 1;
if (p->flags & X_FLIP) {
  if (side != 1) goto _TURN;
} else {
  if (side != 0) goto _TURN;
}
```

### ボスが斬られて倒されたときの処理

anubis, childre, deathtanz, glacierle の 4 体は, 斬られて倒されたとき, 2 つに分かれた体を攻撃と反対の方へ動かしながら減速させる処理 (Death1) がまったく同じ並びで, どれも `u8 right` に最後に攻撃してきたものが右にいたかのフィールドを受けてから IS_BEHIND に渡す

```c
u8 right;
(p->pos).x += VELOCITY(p)->x;
// FAKEMATCH(is-behind-temp): 後ろから被弾したか
right = p->attackedFromRight;
if (IS_BEHIND(p, right)) {
  VELOCITY(p)->x = Q8_MUL(Q8(0.98), VELOCITY(p)->x);
} else {
  VELOCITY(p)->x = Q8_MUL(Q8(0.961), VELOCITY(p)->x);
}
```

### 書き手

印の付いた所のあるファイル (anubis, childre, deathtanz, glacierle, heavy_cannon, heavy_cannon_ball, lemmingles, mettaur, shellcrawler, shotloid) の多くには, [plus-minus-n.md](plus-minus-n.md) の印 (選ぶ前に値を書く形) もある, 同じ書き手か, 同じマクロを使っていた可能性がある

## まだ分からないこと

- 元の書き方 (IS_BEHIND のような向きを比べるマクロだったのか, 一時変数と向きの if / else だったのか), 試した範囲では side を変数に入れる形でしか一致しないので, 変数は原典にもあった可能性が高い
- [plus-minus-n.md](plus-minus-n.md) の選ぶ前に値を書く形とつながるか
