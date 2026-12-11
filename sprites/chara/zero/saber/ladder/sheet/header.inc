.balign 4, 0

.global gCharaGraphics_zero_saber_ladder
gCharaGraphics_zero_saber_ladder:
ZeroSaberLadder0: @ Graphic 0
	graphic BPP4, src=ZeroSaberLadder0_Tiles, size=864, tile=0, rowsize=216

ZeroSaberLadder1: @ Graphic 1
	graphic BPP4, src=ZeroSaberLadder1_Tiles, size=864, tile=0, rowsize=216

ZeroSaberLadder2: @ Graphic 2
	graphic BPP4, src=ZeroSaberLadder2_Tiles, size=1024, tile=0, rowsize=256

ZeroSaberLadder3: @ Graphic 3
	graphic BPP4, src=ZeroSaberLadder3_Tiles, size=1024, tile=0, rowsize=256

ZeroSaberLadder4: @ Graphic 4
	graphic BPP4, src=ZeroSaberLadder4_Tiles, size=896, tile=0, rowsize=224

ZeroSaberLadder5: @ Graphic 5
	graphic BPP4, src=ZeroSaberLadder5_Tiles, size=864, tile=0, rowsize=216

ZeroSaberLadder0_Tiles: .incbin "sprites/chara/zero/saber/ladder/sheet/0.4bpp"

ZeroSaberLadder1_Tiles: .incbin "sprites/chara/zero/saber/ladder/sheet/1.4bpp"

ZeroSaberLadder2_Tiles: .incbin "sprites/chara/zero/saber/ladder/sheet/2.4bpp"

ZeroSaberLadder3_Tiles: .incbin "sprites/chara/zero/saber/ladder/sheet/3.4bpp"

ZeroSaberLadder4_Tiles: .incbin "sprites/chara/zero/saber/ladder/sheet/4.4bpp"

ZeroSaberLadder5_Tiles: .incbin "sprites/chara/zero/saber/ladder/sheet/5.4bpp"
