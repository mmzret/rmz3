.balign 4, 0

.global gCharaGraphics_zero_rod_charge_up_air
gCharaGraphics_zero_rod_charge_up_air:
ZeroRodChargeUpAir0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeUpAir0_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeUpAir1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeUpAir1_Tiles, size=1216, tile=0, rowsize=304

ZeroRodChargeUpAir2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeUpAir2_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeUpAir3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeUpAir3_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeUpAir4: @ Graphic 4
	graphic BPP4, src=ZeroRodChargeUpAir4_Tiles, size=864, tile=0, rowsize=216

ZeroRodChargeUpAir0_Tiles: .incbin "sprites/chara/zero/rod/charge_up_air/sheet/0.4bpp"

ZeroRodChargeUpAir1_Tiles: .incbin "sprites/chara/zero/rod/charge_up_air/sheet/1.4bpp"

ZeroRodChargeUpAir2_Tiles: .incbin "sprites/chara/zero/rod/charge_up_air/sheet/2.4bpp"

ZeroRodChargeUpAir3_Tiles: .incbin "sprites/chara/zero/rod/charge_up_air/sheet/3.4bpp"

ZeroRodChargeUpAir4_Tiles: .incbin "sprites/chara/zero/rod/charge_up_air/sheet/4.4bpp"
