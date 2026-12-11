.balign 4, 0

.global gCharaGraphics_zero_rod_down_air
gCharaGraphics_zero_rod_down_air:
ZeroRodDownAir0: @ Graphic 0
	graphic BPP4, src=ZeroRodDownAir0_Tiles, size=800, tile=0, rowsize=200

ZeroRodDownAir1: @ Graphic 1
	graphic BPP4, src=ZeroRodDownAir1_Tiles, size=1280, tile=0, rowsize=320

ZeroRodDownAir0_Tiles: .incbin "sprites/chara/zero/rod/down_air/sheet/0.4bpp"

ZeroRodDownAir1_Tiles: .incbin "sprites/chara/zero/rod/down_air/sheet/1.4bpp"
