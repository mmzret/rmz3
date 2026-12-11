.balign 4, 0

.global gCharaGraphics_zero_buster_dash
gCharaGraphics_zero_buster_dash:
ZeroBusterDash0: @ Graphic 0
	graphic BPP4, src=ZeroBusterDash0_Tiles, size=576, tile=0, rowsize=144

ZeroBusterDash1: @ Graphic 1
	graphic BPP4, src=ZeroBusterDash1_Tiles, size=1120, tile=0, rowsize=280

ZeroBusterDash2: @ Graphic 2
	graphic BPP4, src=ZeroBusterDash2_Tiles, size=1056, tile=0, rowsize=264

ZeroBusterDash3: @ Graphic 3
	graphic BPP4, src=ZeroBusterDash3_Tiles, size=1120, tile=0, rowsize=280

ZeroBusterDash0_Tiles: .incbin "sprites/chara/zero/buster/dash/sheet/0.4bpp"

ZeroBusterDash1_Tiles: .incbin "sprites/chara/zero/buster/dash/sheet/1.4bpp"

ZeroBusterDash2_Tiles: .incbin "sprites/chara/zero/buster/dash/sheet/2.4bpp"

ZeroBusterDash3_Tiles: .incbin "sprites/chara/zero/buster/dash/sheet/3.4bpp"
