.balign 4, 0

.global gCharaGraphics_zero_wall
gCharaGraphics_zero_wall:
ZeroWall0: @ Graphic 0
	graphic BPP4, src=ZeroWall0_Tiles, size=608, tile=0, rowsize=152

ZeroWall1: @ Graphic 1
	graphic BPP4, src=ZeroWall1_Tiles, size=768, tile=0, rowsize=192

ZeroWall2: @ Graphic 2
	graphic BPP4, src=ZeroWall2_Tiles, size=576, tile=0, rowsize=144

ZeroWall3: @ Graphic 3
	graphic BPP4, src=ZeroWall3_Tiles, size=896, tile=0, rowsize=224

ZeroWall4: @ Graphic 4
	graphic BPP4, src=ZeroWall4_Tiles, size=640, tile=0, rowsize=160

ZeroWall5: @ Graphic 5
	graphic BPP4, src=ZeroWall5_Tiles, size=992, tile=0, rowsize=248

ZeroWall6: @ Graphic 6
	graphic BPP4, src=ZeroWall6_Tiles, size=512, tile=0, rowsize=128

ZeroWall0_Tiles: .incbin "sprites/chara/zero/wall/sheet/0.4bpp"

ZeroWall1_Tiles: .incbin "sprites/chara/zero/wall/sheet/1.4bpp"

ZeroWall2_Tiles: .incbin "sprites/chara/zero/wall/sheet/2.4bpp"

ZeroWall3_Tiles: .incbin "sprites/chara/zero/wall/sheet/3.4bpp"

ZeroWall4_Tiles: .incbin "sprites/chara/zero/wall/sheet/4.4bpp"

ZeroWall5_Tiles: .incbin "sprites/chara/zero/wall/sheet/5.4bpp"

ZeroWall6_Tiles: .incbin "sprites/chara/zero/wall/sheet/6.4bpp"
