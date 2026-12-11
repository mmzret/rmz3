.balign 4, 0

.global gCharaGraphics_zero_rod_charge_up
gCharaGraphics_zero_rod_charge_up:
ZeroRodChargeUp0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeUp0_Tiles, size=704, tile=0, rowsize=176

ZeroRodChargeUp1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeUp1_Tiles, size=1216, tile=0, rowsize=304

ZeroRodChargeUp2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeUp2_Tiles, size=832, tile=0, rowsize=208

ZeroRodChargeUp3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeUp3_Tiles, size=864, tile=0, rowsize=216

ZeroRodChargeUp4: @ Graphic 4
	graphic BPP4, src=ZeroRodChargeUp4_Tiles, size=672, tile=0, rowsize=168

ZeroRodChargeUp0_Tiles: .incbin "sprites/chara/zero/rod/charge_up/sheet/0.4bpp"

ZeroRodChargeUp1_Tiles: .incbin "sprites/chara/zero/rod/charge_up/sheet/1.4bpp"

ZeroRodChargeUp2_Tiles: .incbin "sprites/chara/zero/rod/charge_up/sheet/2.4bpp"

ZeroRodChargeUp3_Tiles: .incbin "sprites/chara/zero/rod/charge_up/sheet/3.4bpp"

ZeroRodChargeUp4_Tiles: .incbin "sprites/chara/zero/rod/charge_up/sheet/4.4bpp"
