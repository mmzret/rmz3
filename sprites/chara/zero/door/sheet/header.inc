.balign 4, 0

.global gCharaGraphics_zero_door
gCharaGraphics_zero_door:
ZeroDoor0: @ Graphic 0
	graphic LZ77|BPP4, src=ZeroDoor0_Tiles, size=932, tile=0, rowsize=288

ZeroDoor1: @ Graphic 1
	graphic LZ77|BPP4, src=ZeroDoor1_Tiles, size=528, tile=0, rowsize=168

ZeroDoor2: @ Graphic 2
	graphic LZ77|BPP4, src=ZeroDoor2_Tiles, size=612, tile=0, rowsize=200

ZeroDoor3: @ Graphic 3
	graphic LZ77|BPP4, src=ZeroDoor3_Tiles, size=940, tile=0, rowsize=304

ZeroDoor4: @ Graphic 4
	graphic LZ77|BPP4, src=ZeroDoor4_Tiles, size=164, tile=0, rowsize=160

ZeroDoor5: @ Graphic 5
	graphic LZ77|BPP4, src=ZeroDoor5_Tiles, size=204, tile=0, rowsize=248

ZeroDoor0_Tiles: .incbin "sprites/chara/zero/door/sheet/0.4bpp.lz"

ZeroDoor1_Tiles: .incbin "sprites/chara/zero/door/sheet/1.4bpp.lz"

ZeroDoor2_Tiles: .incbin "sprites/chara/zero/door/sheet/2.4bpp.lz"

ZeroDoor3_Tiles: .incbin "sprites/chara/zero/door/sheet/3.4bpp.lz"

ZeroDoor4_Tiles: .incbin "sprites/chara/zero/door/sheet/4.4bpp.lz"

ZeroDoor5_Tiles: .incbin "sprites/chara/zero/door/sheet/5.4bpp.lz"
