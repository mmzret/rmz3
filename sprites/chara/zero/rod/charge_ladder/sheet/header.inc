.balign 4, 0

.global gCharaGraphics_zero_rod_charge_ladder
gCharaGraphics_zero_rod_charge_ladder:
ZeroRodChargeLadder0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeLadder0_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeLadder1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeLadder1_Tiles, size=1184, tile=0, rowsize=296

ZeroRodChargeLadder2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeLadder2_Tiles, size=1024, tile=0, rowsize=256

ZeroRodChargeLadder3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeLadder3_Tiles, size=864, tile=0, rowsize=216

ZeroRodChargeLadder0_Tiles: .incbin "sprites/chara/zero/rod/charge_ladder/sheet/0.4bpp"

ZeroRodChargeLadder1_Tiles: .incbin "sprites/chara/zero/rod/charge_ladder/sheet/1.4bpp"

ZeroRodChargeLadder2_Tiles: .incbin "sprites/chara/zero/rod/charge_ladder/sheet/2.4bpp"

ZeroRodChargeLadder3_Tiles: .incbin "sprites/chara/zero/rod/charge_ladder/sheet/3.4bpp"
