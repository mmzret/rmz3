.balign 4, 0

.global gCharaGraphics_zero_rod_rod
gCharaGraphics_zero_rod_rod:
ZeroRodRod0: @ Graphic 0
	graphic BPP4, src=ZeroRodRod0_Tiles, size=608, tile=0, rowsize=152

ZeroRodRod1: @ Graphic 1
	graphic BPP4, src=ZeroRodRod1_Tiles, size=1280, tile=0, rowsize=320

ZeroRodRod2: @ Graphic 2
	graphic BPP4, src=ZeroRodRod2_Tiles, size=704, tile=0, rowsize=176

ZeroRodRod3: @ Graphic 3
	graphic BPP4, src=ZeroRodRod3_Tiles, size=576, tile=0, rowsize=144

ZeroRodRod4: @ Graphic 4
	graphic BPP4, src=ZeroRodRod4_Tiles, size=1280, tile=0, rowsize=320

ZeroRodRod5: @ Graphic 5
	graphic BPP4, src=ZeroRodRod5_Tiles, size=608, tile=0, rowsize=152

ZeroRodRod0_Tiles: .incbin "sprites/chara/zero/rod/rod/sheet/0.4bpp"

ZeroRodRod1_Tiles: .incbin "sprites/chara/zero/rod/rod/sheet/1.4bpp"

ZeroRodRod2_Tiles: .incbin "sprites/chara/zero/rod/rod/sheet/2.4bpp"

ZeroRodRod3_Tiles: .incbin "sprites/chara/zero/rod/rod/sheet/3.4bpp"

ZeroRodRod4_Tiles: .incbin "sprites/chara/zero/rod/rod/sheet/4.4bpp"

ZeroRodRod5_Tiles: .incbin "sprites/chara/zero/rod/rod/sheet/5.4bpp"
