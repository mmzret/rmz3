.balign 4, 0

.global gCharaGraphics_cubit_flame
gCharaGraphics_cubit_flame:
CubitFlame0: @ Graphic 0
	graphic BPP4, src=CubitFlame0_Tiles, size=7552, tile=618, rowsize=1888
	palette src=CubitFlame0_Pal, size=32, dst=5

CubitFlame1: @ Graphic 1
	graphic BPP4, src=CubitFlame1_Tiles, size=7488, tile=618, rowsize=1872
	palette src=CubitFlame1_Pal, size=32, dst=5

CubitFlame2: @ Graphic 2
	graphic BPP4, src=CubitFlame2_Tiles, size=2464, tile=618, rowsize=616
	palette src=CubitFlame2_Pal, size=32, dst=5

CubitFlame0_Tiles: .incbin "sprites/chara/cubit/flame/sheet/0.4bpp"
CubitFlame0_Pal: .incbin "sprites/chara/cubit/flame/sheet/0.gbapal"

CubitFlame1_Tiles: .incbin "sprites/chara/cubit/flame/sheet/1.4bpp"
CubitFlame1_Pal: .incbin "sprites/chara/cubit/flame/sheet/1.gbapal"

CubitFlame2_Tiles: .incbin "sprites/chara/cubit/flame/sheet/2.4bpp"
CubitFlame2_Pal: .incbin "sprites/chara/cubit/flame/sheet/2.gbapal"
