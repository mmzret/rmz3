    .ifndef GUARD_MACROS_SPRITE_INC
    .set GUARD_MACROS_SPRITE_INC, 1

    @ メタスプライト (include/motion.h の Metasprite と Subsprite) を書くためのマクロ

    @ Subsprite のサイズ (OAM の shape << 2 | size)
    .equiv SPR_8x8,   0
    .equiv SPR_16x16, 1
    .equiv SPR_32x32, 2
    .equiv SPR_64x64, 3
    .equiv SPR_16x8,  4
    .equiv SPR_32x8,  5
    .equiv SPR_32x16, 6
    .equiv SPR_64x32, 7
    .equiv SPR_8x16,  8
    .equiv SPR_8x32,  9
    .equiv SPR_16x32, 10
    .equiv SPR_32x64, 11

    @ Subsprite の反転
    .equiv XFLIP, (1 << 0)
    .equiv YFLIP, (1 << 1)

    @ メタスプライトの表 (Metasprite[]) を始める, 続く metasprite のオフセットはこのラベルから数える
    .macro metasprites label:req
        .balign 4, 0
        .global \label
        \label\():
        .set METASPRITE_BASE, \label
    .endm

    @ 1枚のメタスプライト, frame: Subsprite[] の先頭, count: Subsprite の数, sheet: 使うシート (sheet/{sheet}.png)
    @ e.g. metasprite .Lsmoke_0, count=1
    .macro metasprite frame:req, count:req, sheet=0
        .2byte \frame - METASPRITE_BASE
        .byte \count, \sheet
    .endm

    @ メタスプライトを構成する OAM スプライト1つ, x と y はメタスプライトの原点からのずれ
    @ e.g. subsprite SPR_32x16, XFLIP|YFLIP, tile=12, x=0, y=-16
    .macro subsprite size:req, flip=0, tile:req, x:req, y:req
        .2byte (\tile) | ((\flip) << 10) | ((\size) << 12)
        .byte (\x) & 0xFF, (\y) & 0xFF
    .endm

    .endif
