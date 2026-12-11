.balign 4, 0

.global gCharaGraphics_zero_ladder
gCharaGraphics_zero_ladder:
ZeroLadder0: @ Graphic 0
	graphic BPP4, src=ZeroLadder0_Tiles, size=704, tile=0, rowsize=176

ZeroLadder1: @ Graphic 1
	graphic BPP4, src=ZeroLadder1_Tiles, size=768, tile=0, rowsize=192

ZeroLadder2: @ Graphic 2
	graphic BPP4, src=ZeroLadder2_Tiles, size=864, tile=0, rowsize=216

ZeroLadder3: @ Graphic 3
	graphic BPP4, src=ZeroLadder3_Tiles, size=736, tile=0, rowsize=184

ZeroLadder4: @ Graphic 4
	graphic BPP4, src=ZeroLadder4_Tiles, size=928, tile=0, rowsize=232

ZeroLadder5: @ Graphic 5
	graphic BPP4, src=ZeroLadder5_Tiles, size=672, tile=0, rowsize=168

ZeroLadder0_Tiles: .incbin "sprites/chara/zero/ladder/sheet/0.4bpp"

ZeroLadder1_Tiles: .incbin "sprites/chara/zero/ladder/sheet/1.4bpp"

ZeroLadder2_Tiles: .incbin "sprites/chara/zero/ladder/sheet/2.4bpp"

ZeroLadder3_Tiles: .incbin "sprites/chara/zero/ladder/sheet/3.4bpp"

ZeroLadder4_Tiles: .incbin "sprites/chara/zero/ladder/sheet/4.4bpp"

ZeroLadder5_Tiles: .incbin "sprites/chara/zero/ladder/sheet/5.4bpp"
