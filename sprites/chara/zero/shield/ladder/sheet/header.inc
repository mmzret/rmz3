.balign 4, 0

.global gCharaGraphics_zero_shield_ladder
gCharaGraphics_zero_shield_ladder:
ZeroShieldLadder0: @ Graphic 0
	graphic BPP4, src=ZeroShieldLadder0_Tiles, size=1184, tile=0, rowsize=296

ZeroShieldLadder1: @ Graphic 1
	graphic BPP4, src=ZeroShieldLadder1_Tiles, size=896, tile=0, rowsize=224

ZeroShieldLadder2: @ Graphic 2
	graphic BPP4, src=ZeroShieldLadder2_Tiles, size=1280, tile=0, rowsize=320

ZeroShieldLadder0_Tiles: .incbin "sprites/chara/zero/shield/ladder/sheet/0.4bpp"

ZeroShieldLadder1_Tiles: .incbin "sprites/chara/zero/shield/ladder/sheet/1.4bpp"

ZeroShieldLadder2_Tiles: .incbin "sprites/chara/zero/shield/ladder/sheet/2.4bpp"
