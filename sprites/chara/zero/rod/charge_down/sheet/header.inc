.balign 4, 0

.global gCharaGraphics_zero_rod_charge_down
gCharaGraphics_zero_rod_charge_down:
ZeroRodChargeDown0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeDown0_Tiles, size=576, tile=0, rowsize=144

ZeroRodChargeDown1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeDown1_Tiles, size=1088, tile=0, rowsize=272

ZeroRodChargeDown2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeDown2_Tiles, size=640, tile=0, rowsize=160

ZeroRodChargeDown3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeDown3_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeDown4: @ Graphic 4
	graphic BPP4, src=ZeroRodChargeDown4_Tiles, size=704, tile=0, rowsize=176

ZeroRodChargeDown5: @ Graphic 5
	graphic BPP4, src=ZeroRodChargeDown5_Tiles, size=1536, tile=0, rowsize=384

ZeroRodChargeDown6: @ Graphic 6
	graphic BPP4, src=ZeroRodChargeDown6_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeDown0_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/0.4bpp"

ZeroRodChargeDown1_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/1.4bpp"

ZeroRodChargeDown2_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/2.4bpp"

ZeroRodChargeDown3_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/3.4bpp"

ZeroRodChargeDown4_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/4.4bpp"

ZeroRodChargeDown5_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/5.4bpp"

ZeroRodChargeDown6_Tiles: .incbin "sprites/chara/zero/rod/charge_down/sheet/6.4bpp"
