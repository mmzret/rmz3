.balign 4, 0

.global gCharaGraphics_zero_shield_wall
gCharaGraphics_zero_shield_wall:
ZeroShieldWall0: @ Graphic 0
	graphic BPP4, src=ZeroShieldWall0_Tiles, size=1120, tile=0, rowsize=280

ZeroShieldWall1: @ Graphic 1
	graphic BPP4, src=ZeroShieldWall1_Tiles, size=832, tile=0, rowsize=208

ZeroShieldWall2: @ Graphic 2
	graphic BPP4, src=ZeroShieldWall2_Tiles, size=1504, tile=0, rowsize=376

ZeroShieldWall0_Tiles: .incbin "sprites/chara/zero/shield/wall/sheet/0.4bpp"

ZeroShieldWall1_Tiles: .incbin "sprites/chara/zero/shield/wall/sheet/1.4bpp"

ZeroShieldWall2_Tiles: .incbin "sprites/chara/zero/shield/wall/sheet/2.4bpp"
