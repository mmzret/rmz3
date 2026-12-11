.balign 4, 0

.global gCharaGraphics_zero_rod_down
gCharaGraphics_zero_rod_down:
ZeroRodDown0: @ Graphic 0
	graphic BPP4, src=ZeroRodDown0_Tiles, size=608, tile=0, rowsize=152

ZeroRodDown1: @ Graphic 1
	graphic BPP4, src=ZeroRodDown1_Tiles, size=1376, tile=0, rowsize=344

ZeroRodDown2: @ Graphic 2
	graphic BPP4, src=ZeroRodDown2_Tiles, size=704, tile=0, rowsize=176

ZeroRodDown3: @ Graphic 3
	graphic BPP4, src=ZeroRodDown3_Tiles, size=576, tile=0, rowsize=144

ZeroRodDown4: @ Graphic 4
	graphic BPP4, src=ZeroRodDown4_Tiles, size=1440, tile=0, rowsize=360

ZeroRodDown5: @ Graphic 5
	graphic BPP4, src=ZeroRodDown5_Tiles, size=608, tile=0, rowsize=152

ZeroRodDown0_Tiles: .incbin "sprites/chara/zero/rod/down/sheet/0.4bpp"

ZeroRodDown1_Tiles: .incbin "sprites/chara/zero/rod/down/sheet/1.4bpp"

ZeroRodDown2_Tiles: .incbin "sprites/chara/zero/rod/down/sheet/2.4bpp"

ZeroRodDown3_Tiles: .incbin "sprites/chara/zero/rod/down/sheet/3.4bpp"

ZeroRodDown4_Tiles: .incbin "sprites/chara/zero/rod/down/sheet/4.4bpp"

ZeroRodDown5_Tiles: .incbin "sprites/chara/zero/rod/down/sheet/5.4bpp"
