.balign 4, 0

.global gCharaGraphics_zero_shield_throw_ladder
gCharaGraphics_zero_shield_throw_ladder:
ZeroShieldThrowLadder0: @ Graphic 0
	graphic BPP4, src=ZeroShieldThrowLadder0_Tiles, size=832, tile=0, rowsize=208

ZeroShieldThrowLadder1: @ Graphic 1
	graphic BPP4, src=ZeroShieldThrowLadder1_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowLadder2: @ Graphic 2
	graphic BPP4, src=ZeroShieldThrowLadder2_Tiles, size=800, tile=0, rowsize=200

ZeroShieldThrowLadder3: @ Graphic 3
	graphic BPP4, src=ZeroShieldThrowLadder3_Tiles, size=832, tile=0, rowsize=208

ZeroShieldThrowLadder4: @ Graphic 4
	graphic BPP4, src=ZeroShieldThrowLadder4_Tiles, size=1120, tile=0, rowsize=280

ZeroShieldThrowLadder5: @ Graphic 5
	graphic BPP4, src=ZeroShieldThrowLadder5_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowLadder6: @ Graphic 6
	graphic BPP4, src=ZeroShieldThrowLadder6_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowLadder0_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/0.4bpp"

ZeroShieldThrowLadder1_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/1.4bpp"

ZeroShieldThrowLadder2_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/2.4bpp"

ZeroShieldThrowLadder3_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/3.4bpp"

ZeroShieldThrowLadder4_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/4.4bpp"

ZeroShieldThrowLadder5_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/5.4bpp"

ZeroShieldThrowLadder6_Tiles: .incbin "sprites/chara/zero/shield/throw_ladder/sheet/6.4bpp"
