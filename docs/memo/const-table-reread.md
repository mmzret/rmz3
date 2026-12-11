# const の表を, 元の命令は書き換わりうる表として読んでいる

いくつかの関数で, 元の命令は `static const` の表から引いた値を, あとの書き込みのあとで読み直したり, 書いた 1 バイトを比べる前にもう一度 0 で広げたりしている, こちらの C で表を `const` のまま引くと, コンパイラはその読み直しや広げ直しをしないので一致しない

表の宣言から `const` を外すと命令列が一致する, ただし表はどれも自分のファイルの `.rodata` の中ほど (前後は `const` の表) にあるので, 元の定義も `const` だったと考えられる, 置き場所と読み方が食い違っていて, まだこれを説明できる書き方は見つかっていない

## 箇所

| 関数 | 表 | 表を const なしで宣言したとき |
| --- | --- | --- |
| Intro_DrawLogoLetters (`src/intro.c`) | `sLogoLetterOffsets` | 命令列が一致 |
| BabyElf_ChooseNextMode (`src/boss/baby_elf.c`) | `sBabyElfModes` | 命令列が一致 |
| Deathtanz_PrepareJump (`src/boss/deathtanz.c`) | `sDeathtanzJumpLengths` | 命令列が一致 |
| CielMinigame_Update (`src/game/minigame/ciel.c`) | `sCursorMoves` | 一致, `static u8` に `section(".rodata")` を付けて ROM も OK |
| CannonHopper_Mode4 (`src/enemy/cannon_hopper.c`) | `sCannonHopperShotXs`, `sCannonHopperShotYs` | 読み直しは一致するが, ほかの残差が残る |
| AnatreForest_Draw (`src/stage/anatre_forest/map_def.c`) | `sSphereFrames` | 一致, `static u8` に `section(".rodata")` を付けて ROM も OK, この形で MATCHING にしてある (const のままだと, 呼び出しのあとの読み直しが消え, ループの後の 表+1 も定数アドレスとして GCSE にループの前へ持ち上げられる) |

AnatreForest_Draw だけは, 不自然なのを承知で表を `static u8` + `section(".rodata")` にして一致させ, 表の宣言 (前方宣言と定義) に `// FAKEMATCH(const-table-reread)` を付けてある, ほかは NON_MATCH のままにしてあり, 下書きの注記にこのメモの名前を書いてあるので, 箇所はどちらも次で出す

```sh
grep -rn "const-table-reread" src
```

Mellnet_Mode6 と Childre_ChooseNextMode も表を引く所の残差だが, 表の宣言から `const` を外しても差が変わらないので, この症状ではない

## 分かったこと

### agbcc で const の表が書き換わらない扱いになる仕組み

- `c-decl.c` 5212〜5218 行: 配列の変数は, `const` を要素の型へ移したあとも変数自体の `const` を残す (外す処理が `#if 0` になっている)
- `c-decl.c` 4568 行: `typedef const ...` の型で宣言しても変数は `const` になる
- `varasm.c` 732〜733 行: `const` の変数の RTL に `RTX_UNCHANGING_P` (書き換わらない印) を付ける, 配列として引いた読み込みはこの印を引き継ぐ
- `alias.c` 1229〜1231 行: 印の付いた読み込みはどの書き込みとも重ならないとみなされる, そのため書き込みのあとでも前に読んだ値をそのまま使う
- `expr.c` 5270〜5275 行: ポインタ越しの読み込み (`*p`, `p[i]`) には印を付けない (変数が `static` でないため)

### 試した書き方

Intro_DrawLogoLetters で試した

- 表の宣言から `const` を外す: 命令列が一致する
- 使う側でポインタにキャストして読む (`((Coords32*)sLogoLetterOffsets)[step]`): 読み直しは出るが, 表の番地の作り方が変わって 3 命令違う
- 使う側で配列型にキャストして読む (`(*(Coords32 (*)[4])&sLogoLetterOffsets)[step]`): ポインタと同じ
- 元の命令は「表の番地そのもの + 添字」で引いていて, これは表の変数を配列として引いたときの形, ポインタやキャストを通すと番地を先にレジスタに置く形になる

Deathtanz_PrepareJump では, 使う側を `((u8*)sDeathtanzJumpLengths)[...]` にすると比較は一致するが, 表の番地を読む位置が乱数の後へずれる (宣言から `const` を外したときは全部一致する)

### const なしの変数が .rodata に置かれる条件

- `output.h` 466〜472 行 (`DECL_READONLY_SECTION`) と `varasm.c` 386〜419 行 (`variable_section`): 変数が `.rodata` に置かれるのは, `const` が付いていて初期値が定数のときか, `__attribute__((section(".rodata")))` で置き場所を名指ししたときだけ, それ以外の初期値付きの変数は `.data` に置かれる
- `varasm.c` 2725 行: 文字列リテラルなどの定数も `.rodata` に置かれるが, 定数にも書き換わらない印が付くので読み直しは起きない

## 検討して退けた仮説

- 表を別のファイルで `const` で定義し, 使うファイルからは `const` なしの `extern` で見ていた: 表はどれも使う関数と同じファイルの `.rodata` の中ほどにあるので, 置き場所がこの仮説を支えていない
- 表をローカルの配列に一度写してから読んでいた: 元の命令は表の番地 (`ldr rN, =表`) から直接読んでいて, 写す命令 (`ldmia` / `stmia` や `memcpy`) も `[sp, #n]` からの読み込みもない, スタックも表を写せる大きさがない (Intro_DrawLogoLetters は 12 バイト)
- ファイルの頭の前方宣言だけ `const` なしで, 末尾の定義は `const` だった: `static u8 sTbl[16];` と `static const u8 sTbl[16] = {...};` を並べた小さなファイルで試すと, 書いた 1 バイトを `lsl #0x18` してから比べる元と同じ形になり, 表も `.rodata` に置かれる, ただし agbcc は conflicting types のエラー (終了コード 1) にする (`.s` は最後まで出力される), 元の開発環境でこのエラーが毎回見逃されていたと考えるのは無理がある
- `const` を付けずに `.rodata` に置く定義: 上のとおり `section(".rodata")` を名指しするしかなく, 自然な書き方ではない

## まだ分からないこと

- 元の定義が `const` で `.rodata` にあるのに, 読み込みに書き換わらない印が付いていない理由
