.balign 4, 0

.global gCharaGraphics_zero_saber_wall
gCharaGraphics_zero_saber_wall:
ZeroSaberWall0: @ Graphic 0
	graphic BPP4, src=ZeroSaberWall0_Tiles, size=1120, tile=0, rowsize=280

ZeroSaberWall1: @ Graphic 1
	graphic BPP4, src=ZeroSaberWall1_Tiles, size=640, tile=0, rowsize=160

ZeroSaberWall2: @ Graphic 2
	graphic BPP4, src=ZeroSaberWall2_Tiles, size=672, tile=0, rowsize=168

ZeroSaberWall3: @ Graphic 3
	graphic BPP4, src=ZeroSaberWall3_Tiles, size=928, tile=0, rowsize=232

ZeroSaberWall4: @ Graphic 4
	graphic BPP4, src=ZeroSaberWall4_Tiles, size=864, tile=0, rowsize=216

ZeroSaberWall5: @ Graphic 5
	graphic BPP4, src=ZeroSaberWall5_Tiles, size=1216, tile=0, rowsize=304

ZeroSaberWall6: @ Graphic 6
	graphic BPP4, src=ZeroSaberWall6_Tiles, size=576, tile=0, rowsize=144

ZeroSaberWall0_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/0.4bpp"

ZeroSaberWall1_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/1.4bpp"

ZeroSaberWall2_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/2.4bpp"

ZeroSaberWall3_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/3.4bpp"

ZeroSaberWall4_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/4.4bpp"

ZeroSaberWall5_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/5.4bpp"

ZeroSaberWall6_Tiles: .incbin "sprites/chara/zero/saber/wall/sheet/6.4bpp"
