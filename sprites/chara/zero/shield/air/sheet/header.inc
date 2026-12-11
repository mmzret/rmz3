.balign 4, 0

.global gCharaGraphics_zero_shield_air
gCharaGraphics_zero_shield_air:
ZeroShieldAir0: @ Graphic 0
	graphic BPP4, src=ZeroShieldAir0_Tiles, size=1248, tile=0, rowsize=312

ZeroShieldAir1: @ Graphic 1
	graphic BPP4, src=ZeroShieldAir1_Tiles, size=928, tile=0, rowsize=232

ZeroShieldAir2: @ Graphic 2
	graphic BPP4, src=ZeroShieldAir2_Tiles, size=1504, tile=0, rowsize=376

ZeroShieldAir0_Tiles: .incbin "sprites/chara/zero/shield/air/sheet/0.4bpp"

ZeroShieldAir1_Tiles: .incbin "sprites/chara/zero/shield/air/sheet/1.4bpp"

ZeroShieldAir2_Tiles: .incbin "sprites/chara/zero/shield/air/sheet/2.4bpp"
