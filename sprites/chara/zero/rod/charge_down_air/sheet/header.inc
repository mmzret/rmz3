.balign 4, 0

.global gCharaGraphics_zero_rod_charge_down_air
gCharaGraphics_zero_rod_charge_down_air:
ZeroRodChargeDownAir0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeDownAir0_Tiles, size=608, tile=0, rowsize=152

ZeroRodChargeDownAir1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeDownAir1_Tiles, size=1088, tile=0, rowsize=272

ZeroRodChargeDownAir2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeDownAir2_Tiles, size=608, tile=0, rowsize=152

ZeroRodChargeDownAir3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeDownAir3_Tiles, size=608, tile=0, rowsize=152

ZeroRodChargeDownAir4: @ Graphic 4
	graphic BPP4, src=ZeroRodChargeDownAir4_Tiles, size=768, tile=0, rowsize=192

ZeroRodChargeDownAir5: @ Graphic 5
	graphic BPP4, src=ZeroRodChargeDownAir5_Tiles, size=1536, tile=0, rowsize=384

ZeroRodChargeDownAir6: @ Graphic 6
	graphic BPP4, src=ZeroRodChargeDownAir6_Tiles, size=736, tile=0, rowsize=184

ZeroRodChargeDownAir0_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/0.4bpp"

ZeroRodChargeDownAir1_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/1.4bpp"

ZeroRodChargeDownAir2_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/2.4bpp"

ZeroRodChargeDownAir3_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/3.4bpp"

ZeroRodChargeDownAir4_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/4.4bpp"

ZeroRodChargeDownAir5_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/5.4bpp"

ZeroRodChargeDownAir6_Tiles: .incbin "sprites/chara/zero/rod/charge_down_air/sheet/6.4bpp"
