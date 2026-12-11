.balign 4, 0

.global gCharaGraphics_zero_rod_charge
gCharaGraphics_zero_rod_charge:
ZeroRodCharge0: @ Graphic 0
	graphic BPP4, src=ZeroRodCharge0_Tiles, size=736, tile=0, rowsize=184

ZeroRodCharge1: @ Graphic 1
	graphic BPP4, src=ZeroRodCharge1_Tiles, size=1120, tile=0, rowsize=280

ZeroRodCharge2: @ Graphic 2
	graphic BPP4, src=ZeroRodCharge2_Tiles, size=800, tile=0, rowsize=200

ZeroRodCharge3: @ Graphic 3
	graphic BPP4, src=ZeroRodCharge3_Tiles, size=800, tile=0, rowsize=200

ZeroRodCharge4: @ Graphic 4
	graphic BPP4, src=ZeroRodCharge4_Tiles, size=704, tile=0, rowsize=176

ZeroRodCharge0_Tiles: .incbin "sprites/chara/zero/rod/charge/sheet/0.4bpp"

ZeroRodCharge1_Tiles: .incbin "sprites/chara/zero/rod/charge/sheet/1.4bpp"

ZeroRodCharge2_Tiles: .incbin "sprites/chara/zero/rod/charge/sheet/2.4bpp"

ZeroRodCharge3_Tiles: .incbin "sprites/chara/zero/rod/charge/sheet/3.4bpp"

ZeroRodCharge4_Tiles: .incbin "sprites/chara/zero/rod/charge/sheet/4.4bpp"
