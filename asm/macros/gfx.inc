    .ifndef GUARD_MACROS_GFX_INC
    .set GUARD_MACROS_GFX_INC, 1

    @ Graphic.props
    .equiv MAP2D,   (1 << 0)
    .equiv LZ77,    (1 << 1)
    .equiv NO_PAL,  (1 << 2)
    .equiv BPP4,    (1 << 5)
    .equiv BPP8,    (1 << 6)

    @ Graphic (include/gfx.h) を1つ書く
    @ props: MAP2D や LZ77 などの OR, src: データ, size: バイト数, tile: VRAM のタイル番号, rowsize: 1行のバイト数 (MAP2D のとき)
    @ e.g. graphic LZ77|BPP4, src=1f, size=460, tile=863, rowsize=32
    .macro graphic props=0, src:req, size:req, tile:req, rowsize:req
        .4byte \src - .
        .4byte (\size) | ((\tile) << 22)
        .2byte \rowsize, \props
    .endm

    @ Palette (include/gfx.h) を1つ書く
    @ src: データ, size: バイト数, dst: パレット番号, lz77: LZ77 圧縮されているか
    @ e.g. palette src=2f, size=64, dst=11
    .macro palette src:req, size:req, dst:req, lz77=0
        .4byte \src - .
        .2byte \size
        .byte \lz77, \dst
    .endm

    .endif // GUARD_MACROS_ENUM_INC
