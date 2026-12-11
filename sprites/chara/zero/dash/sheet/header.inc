.balign 4, 0

.global gCharaGraphics_zero_dash
gCharaGraphics_zero_dash:
ZeroDash0: @ Graphic 0
	graphic BPP4, src=ZeroDash0_Tiles, size=1088, tile=0, rowsize=272

ZeroDash1: @ Graphic 1
	graphic BPP4, src=ZeroDash1_Tiles, size=928, tile=0, rowsize=232

ZeroDash2: @ Graphic 2
	graphic BPP4, src=ZeroDash2_Tiles, size=1216, tile=0, rowsize=304

ZeroDash0_Tiles: .incbin "sprites/chara/zero/dash/sheet/0.4bpp"

ZeroDash1_Tiles: .incbin "sprites/chara/zero/dash/sheet/1.4bpp"

ZeroDash2_Tiles: .incbin "sprites/chara/zero/dash/sheet/2.4bpp"
