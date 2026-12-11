.balign 4, 0

.global gCharaGraphics_zero_saber_air
gCharaGraphics_zero_saber_air:
ZeroSaberAir0: @ Graphic 0
	graphic BPP4, src=ZeroSaberAir0_Tiles, size=640, tile=0, rowsize=160

ZeroSaberAir1: @ Graphic 1
	graphic BPP4, src=ZeroSaberAir1_Tiles, size=608, tile=0, rowsize=152

ZeroSaberAir2: @ Graphic 2
	graphic BPP4, src=ZeroSaberAir2_Tiles, size=992, tile=0, rowsize=248

ZeroSaberAir3: @ Graphic 3
	graphic BPP4, src=ZeroSaberAir3_Tiles, size=1056, tile=0, rowsize=264

ZeroSaberAir4: @ Graphic 4
	graphic BPP4, src=ZeroSaberAir4_Tiles, size=608, tile=0, rowsize=152

ZeroSaberAir0_Tiles: .incbin "sprites/chara/zero/saber/air/sheet/0.4bpp"

ZeroSaberAir1_Tiles: .incbin "sprites/chara/zero/saber/air/sheet/1.4bpp"

ZeroSaberAir2_Tiles: .incbin "sprites/chara/zero/saber/air/sheet/2.4bpp"

ZeroSaberAir3_Tiles: .incbin "sprites/chara/zero/saber/air/sheet/3.4bpp"

ZeroSaberAir4_Tiles: .incbin "sprites/chara/zero/saber/air/sheet/4.4bpp"
