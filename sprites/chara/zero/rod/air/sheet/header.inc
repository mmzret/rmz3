.balign 4, 0

.global gCharaGraphics_zero_rod_air
gCharaGraphics_zero_rod_air:
ZeroRodAir0: @ Graphic 0
	graphic BPP4, src=ZeroRodAir0_Tiles, size=736, tile=0, rowsize=184

ZeroRodAir1: @ Graphic 1
	graphic BPP4, src=ZeroRodAir1_Tiles, size=1184, tile=0, rowsize=296

ZeroRodAir2: @ Graphic 2
	graphic BPP4, src=ZeroRodAir2_Tiles, size=832, tile=0, rowsize=208

ZeroRodAir0_Tiles: .incbin "sprites/chara/zero/rod/air/sheet/0.4bpp"

ZeroRodAir1_Tiles: .incbin "sprites/chara/zero/rod/air/sheet/1.4bpp"

ZeroRodAir2_Tiles: .incbin "sprites/chara/zero/rod/air/sheet/2.4bpp"
