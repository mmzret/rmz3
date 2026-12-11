.balign 4, 0

.global gCharaGraphics_zero_buster_buster
gCharaGraphics_zero_buster_buster:
ZeroBusterBuster0: @ Graphic 0
	graphic BPP4, src=ZeroBusterBuster0_Tiles, size=896, tile=0, rowsize=224

ZeroBusterBuster1: @ Graphic 1
	graphic BPP4, src=ZeroBusterBuster1_Tiles, size=1184, tile=0, rowsize=296

ZeroBusterBuster2: @ Graphic 2
	graphic BPP4, src=ZeroBusterBuster2_Tiles, size=768, tile=0, rowsize=192

ZeroBusterBuster3: @ Graphic 3
	graphic BPP4, src=ZeroBusterBuster3_Tiles, size=736, tile=0, rowsize=184

ZeroBusterBuster4: @ Graphic 4
	graphic BPP4, src=ZeroBusterBuster4_Tiles, size=928, tile=0, rowsize=232

ZeroBusterBuster5: @ Graphic 5
	graphic BPP4, src=ZeroBusterBuster5_Tiles, size=1152, tile=0, rowsize=288

ZeroBusterBuster0_Tiles: .incbin "sprites/chara/zero/buster/buster/sheet/0.4bpp"

ZeroBusterBuster1_Tiles: .incbin "sprites/chara/zero/buster/buster/sheet/1.4bpp"

ZeroBusterBuster2_Tiles: .incbin "sprites/chara/zero/buster/buster/sheet/2.4bpp"

ZeroBusterBuster3_Tiles: .incbin "sprites/chara/zero/buster/buster/sheet/3.4bpp"

ZeroBusterBuster4_Tiles: .incbin "sprites/chara/zero/buster/buster/sheet/4.4bpp"

ZeroBusterBuster5_Tiles: .incbin "sprites/chara/zero/buster/buster/sheet/5.4bpp"
