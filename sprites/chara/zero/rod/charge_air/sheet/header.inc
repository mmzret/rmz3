.balign 4, 0

.global gCharaGraphics_zero_rod_charge_air
gCharaGraphics_zero_rod_charge_air:
ZeroRodChargeAir0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeAir0_Tiles, size=800, tile=0, rowsize=200

ZeroRodChargeAir1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeAir1_Tiles, size=1344, tile=0, rowsize=336

ZeroRodChargeAir2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeAir2_Tiles, size=864, tile=0, rowsize=216

ZeroRodChargeAir3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeAir3_Tiles, size=864, tile=0, rowsize=216

ZeroRodChargeAir4: @ Graphic 4
	graphic BPP4, src=ZeroRodChargeAir4_Tiles, size=832, tile=0, rowsize=208

ZeroRodChargeAir0_Tiles: .incbin "sprites/chara/zero/rod/charge_air/sheet/0.4bpp"

ZeroRodChargeAir1_Tiles: .incbin "sprites/chara/zero/rod/charge_air/sheet/1.4bpp"

ZeroRodChargeAir2_Tiles: .incbin "sprites/chara/zero/rod/charge_air/sheet/2.4bpp"

ZeroRodChargeAir3_Tiles: .incbin "sprites/chara/zero/rod/charge_air/sheet/3.4bpp"

ZeroRodChargeAir4_Tiles: .incbin "sprites/chara/zero/rod/charge_air/sheet/4.4bpp"
