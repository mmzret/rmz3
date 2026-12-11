.balign 4, 0

.global gCharaGraphics_zero_rod_ladder
gCharaGraphics_zero_rod_ladder:
ZeroRodLadder0: @ Graphic 0
	graphic BPP4, src=ZeroRodLadder0_Tiles, size=736, tile=0, rowsize=184

ZeroRodLadder1: @ Graphic 1
	graphic BPP4, src=ZeroRodLadder1_Tiles, size=1056, tile=0, rowsize=264

ZeroRodLadder2: @ Graphic 2
	graphic BPP4, src=ZeroRodLadder2_Tiles, size=864, tile=0, rowsize=216

ZeroRodLadder0_Tiles: .incbin "sprites/chara/zero/rod/ladder/sheet/0.4bpp"

ZeroRodLadder1_Tiles: .incbin "sprites/chara/zero/rod/ladder/sheet/1.4bpp"

ZeroRodLadder2_Tiles: .incbin "sprites/chara/zero/rod/ladder/sheet/2.4bpp"
