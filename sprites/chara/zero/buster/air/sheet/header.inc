.balign 4, 0

.global gCharaGraphics_zero_buster_air
gCharaGraphics_zero_buster_air:
ZeroBusterAir0: @ Graphic 0
	graphic BPP4, src=ZeroBusterAir0_Tiles, size=1184, tile=0, rowsize=296

ZeroBusterAir1: @ Graphic 1
	graphic BPP4, src=ZeroBusterAir1_Tiles, size=896, tile=0, rowsize=224

ZeroBusterAir2: @ Graphic 2
	graphic BPP4, src=ZeroBusterAir2_Tiles, size=800, tile=0, rowsize=200

ZeroBusterAir3: @ Graphic 3
	graphic BPP4, src=ZeroBusterAir3_Tiles, size=704, tile=0, rowsize=176

ZeroBusterAir4: @ Graphic 4
	graphic BPP4, src=ZeroBusterAir4_Tiles, size=1536, tile=0, rowsize=384

ZeroBusterAir5: @ Graphic 5
	graphic BPP4, src=ZeroBusterAir5_Tiles, size=1504, tile=0, rowsize=376

ZeroBusterAir0_Tiles: .incbin "sprites/chara/zero/buster/air/sheet/0.4bpp"

ZeroBusterAir1_Tiles: .incbin "sprites/chara/zero/buster/air/sheet/1.4bpp"

ZeroBusterAir2_Tiles: .incbin "sprites/chara/zero/buster/air/sheet/2.4bpp"

ZeroBusterAir3_Tiles: .incbin "sprites/chara/zero/buster/air/sheet/3.4bpp"

ZeroBusterAir4_Tiles: .incbin "sprites/chara/zero/buster/air/sheet/4.4bpp"

ZeroBusterAir5_Tiles: .incbin "sprites/chara/zero/buster/air/sheet/5.4bpp"
