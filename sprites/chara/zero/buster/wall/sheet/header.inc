.balign 4, 0

.global gCharaGraphics_zero_buster_wall
gCharaGraphics_zero_buster_wall:
ZeroBusterWall0: @ Graphic 0
	graphic BPP4, src=ZeroBusterWall0_Tiles, size=736, tile=0, rowsize=184

ZeroBusterWall1: @ Graphic 1
	graphic BPP4, src=ZeroBusterWall1_Tiles, size=800, tile=0, rowsize=200

ZeroBusterWall2: @ Graphic 2
	graphic BPP4, src=ZeroBusterWall2_Tiles, size=896, tile=0, rowsize=224

ZeroBusterWall3: @ Graphic 3
	graphic BPP4, src=ZeroBusterWall3_Tiles, size=864, tile=0, rowsize=216

ZeroBusterWall4: @ Graphic 4
	graphic BPP4, src=ZeroBusterWall4_Tiles, size=1248, tile=0, rowsize=312

ZeroBusterWall0_Tiles: .incbin "sprites/chara/zero/buster/wall/sheet/0.4bpp"

ZeroBusterWall1_Tiles: .incbin "sprites/chara/zero/buster/wall/sheet/1.4bpp"

ZeroBusterWall2_Tiles: .incbin "sprites/chara/zero/buster/wall/sheet/2.4bpp"

ZeroBusterWall3_Tiles: .incbin "sprites/chara/zero/buster/wall/sheet/3.4bpp"

ZeroBusterWall4_Tiles: .incbin "sprites/chara/zero/buster/wall/sheet/4.4bpp"
