.balign 4, 0

.global gCharaGraphics_zero_saber_smash
gCharaGraphics_zero_saber_smash:
ZeroSaberSmash0: @ Graphic 0
	graphic BPP4, src=ZeroSaberSmash0_Tiles, size=1408, tile=0, rowsize=352

ZeroSaberSmash1: @ Graphic 1
	graphic BPP4, src=ZeroSaberSmash1_Tiles, size=640, tile=0, rowsize=160

ZeroSaberSmash2: @ Graphic 2
	graphic BPP4, src=ZeroSaberSmash2_Tiles, size=1184, tile=0, rowsize=296

ZeroSaberSmash0_Tiles: .incbin "sprites/chara/zero/saber/smash/sheet/0.4bpp"

ZeroSaberSmash1_Tiles: .incbin "sprites/chara/zero/saber/smash/sheet/1.4bpp"

ZeroSaberSmash2_Tiles: .incbin "sprites/chara/zero/saber/smash/sheet/2.4bpp"
