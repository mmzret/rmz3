.balign 4, 0

.global gCharaGraphics_zero_saber_split_heaven
gCharaGraphics_zero_saber_split_heaven:
ZeroSaberSplitHeaven0: @ Graphic 0
	graphic BPP4, src=ZeroSaberSplitHeaven0_Tiles, size=1440, tile=0, rowsize=360

ZeroSaberSplitHeaven1: @ Graphic 1
	graphic BPP4, src=ZeroSaberSplitHeaven1_Tiles, size=736, tile=0, rowsize=184

ZeroSaberSplitHeaven2: @ Graphic 2
	graphic BPP4, src=ZeroSaberSplitHeaven2_Tiles, size=1120, tile=0, rowsize=280

ZeroSaberSplitHeaven3: @ Graphic 3
	graphic BPP4, src=ZeroSaberSplitHeaven3_Tiles, size=768, tile=0, rowsize=192

ZeroSaberSplitHeaven0_Tiles: .incbin "sprites/chara/zero/saber/split_heaven/sheet/0.4bpp"

ZeroSaberSplitHeaven1_Tiles: .incbin "sprites/chara/zero/saber/split_heaven/sheet/1.4bpp"

ZeroSaberSplitHeaven2_Tiles: .incbin "sprites/chara/zero/saber/split_heaven/sheet/2.4bpp"

ZeroSaberSplitHeaven3_Tiles: .incbin "sprites/chara/zero/saber/split_heaven/sheet/3.4bpp"
