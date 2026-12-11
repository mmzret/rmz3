.balign 4, 0

.global gCharaGraphics_zero_rod_up_air
gCharaGraphics_zero_rod_up_air:
ZeroRodUpAir0: @ Graphic 0
	graphic BPP4, src=ZeroRodUpAir0_Tiles, size=736, tile=0, rowsize=184

ZeroRodUpAir1: @ Graphic 1
	graphic BPP4, src=ZeroRodUpAir1_Tiles, size=1120, tile=0, rowsize=280

ZeroRodUpAir2: @ Graphic 2
	graphic BPP4, src=ZeroRodUpAir2_Tiles, size=832, tile=0, rowsize=208

ZeroRodUpAir0_Tiles: .incbin "sprites/chara/zero/rod/up_air/sheet/0.4bpp"

ZeroRodUpAir1_Tiles: .incbin "sprites/chara/zero/rod/up_air/sheet/1.4bpp"

ZeroRodUpAir2_Tiles: .incbin "sprites/chara/zero/rod/up_air/sheet/2.4bpp"
