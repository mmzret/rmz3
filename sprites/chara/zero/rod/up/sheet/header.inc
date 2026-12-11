.balign 4, 0

.global gCharaGraphics_zero_rod_up
gCharaGraphics_zero_rod_up:
ZeroRodUp0: @ Graphic 0
	graphic BPP4, src=ZeroRodUp0_Tiles, size=608, tile=0, rowsize=152

ZeroRodUp1: @ Graphic 1
	graphic BPP4, src=ZeroRodUp1_Tiles, size=1376, tile=0, rowsize=344

ZeroRodUp2: @ Graphic 2
	graphic BPP4, src=ZeroRodUp2_Tiles, size=704, tile=0, rowsize=176

ZeroRodUp3: @ Graphic 3
	graphic BPP4, src=ZeroRodUp3_Tiles, size=576, tile=0, rowsize=144

ZeroRodUp4: @ Graphic 4
	graphic BPP4, src=ZeroRodUp4_Tiles, size=1472, tile=0, rowsize=368

ZeroRodUp5: @ Graphic 5
	graphic BPP4, src=ZeroRodUp5_Tiles, size=608, tile=0, rowsize=152

ZeroRodUp0_Tiles: .incbin "sprites/chara/zero/rod/up/sheet/0.4bpp"

ZeroRodUp1_Tiles: .incbin "sprites/chara/zero/rod/up/sheet/1.4bpp"

ZeroRodUp2_Tiles: .incbin "sprites/chara/zero/rod/up/sheet/2.4bpp"

ZeroRodUp3_Tiles: .incbin "sprites/chara/zero/rod/up/sheet/3.4bpp"

ZeroRodUp4_Tiles: .incbin "sprites/chara/zero/rod/up/sheet/4.4bpp"

ZeroRodUp5_Tiles: .incbin "sprites/chara/zero/rod/up/sheet/5.4bpp"
