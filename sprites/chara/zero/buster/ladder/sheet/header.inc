.balign 4, 0

.global gCharaGraphics_zero_buster_ladder
gCharaGraphics_zero_buster_ladder:
ZeroBusterLadder0: @ Graphic 0
	graphic BPP4, src=ZeroBusterLadder0_Tiles, size=704, tile=0, rowsize=176

ZeroBusterLadder1: @ Graphic 1
	graphic BPP4, src=ZeroBusterLadder1_Tiles, size=1024, tile=0, rowsize=256

ZeroBusterLadder2: @ Graphic 2
	graphic BPP4, src=ZeroBusterLadder2_Tiles, size=800, tile=0, rowsize=200

ZeroBusterLadder0_Tiles: .incbin "sprites/chara/zero/buster/ladder/sheet/0.4bpp"

ZeroBusterLadder1_Tiles: .incbin "sprites/chara/zero/buster/ladder/sheet/1.4bpp"

ZeroBusterLadder2_Tiles: .incbin "sprites/chara/zero/buster/ladder/sheet/2.4bpp"
