.balign 4, 0

.global gCharaGraphics_zero_rod_wall
gCharaGraphics_zero_rod_wall:
ZeroRodWall0: @ Graphic 0
	graphic BPP4, src=ZeroRodWall0_Tiles, size=640, tile=0, rowsize=160

ZeroRodWall1: @ Graphic 1
	graphic BPP4, src=ZeroRodWall1_Tiles, size=1120, tile=0, rowsize=280

ZeroRodWall2: @ Graphic 2
	graphic BPP4, src=ZeroRodWall2_Tiles, size=832, tile=0, rowsize=208

ZeroRodWall0_Tiles: .incbin "sprites/chara/zero/rod/wall/sheet/0.4bpp"

ZeroRodWall1_Tiles: .incbin "sprites/chara/zero/rod/wall/sheet/1.4bpp"

ZeroRodWall2_Tiles: .incbin "sprites/chara/zero/rod/wall/sheet/2.4bpp"
