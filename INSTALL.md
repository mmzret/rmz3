# Installation

> [!NOTE]
> `rmz3` uses the same toolchain as [pret](https://github.com/pret), so follow [pret's INSTALL.md](https://github.com/pret/pokeemerald/blob/6eb688876d34d43096a276e690ae46b8853e03ac/INSTALL.md).

## Prerequisites

In addition to [pret's toolchain](https://github.com/pret/pokeemerald/blob/6eb688876d34d43096a276e690ae46b8853e03ac/INSTALL.md), `rmz3` requires the additional software.

- [Deno](https://deno.com/): Used as a build script.

## Installation

```sh
> git clone https://github.com/mmzret/rmz3

> git clone https://github.com/pret/agbcc
> cd agbcc
> ./build.sh
> ./install.sh ../rmz3
> cd ../

# Build rmz3
> cd ./rmz3
> make
```

## Directory structure

```sh
rmz3/
  ├── asm                    # まだデコンパイルが完了していないARMアセンブリをここに置いています。ここのファイルは直接アセンブルしないで 別のディレクトリ(ほとんど `src/`) のファイルからインクルードして利用しています。
  ├── src                    # gcc (AGBCC or devkitARM) でコンパイル/アセンブルするC/ARMアセンブリのソースコードを置いています。
  ├── include                # ヘッダファイルを置いています。 また include/constants/ のヘッダファイルは、C/ARMアセンブリのソースコードからインクルードして利用することを想定しています。
  ├── data/graphics/sprites  # ゲームアセットが入っていますが、分類が不十分なので、整理する予定です。 
  ├── linker                 # リンカスクリプトを置いています。
  ├── sound                  # サウンド関連のファイルを置いています。(.s が入っていますが、個人的には後で .inc にして、 src からインクルードする形にしたいです)
  └── tools                  # ビルドツールやデータダンプツールを置いています。詳細は tools/README.md を参照してください。
```
