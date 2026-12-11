.balign 4, 0

.global gCharaGraphics_deathtanz
gCharaGraphics_deathtanz:
Deathtanz0: @ Graphic 0
	graphic BPP4, src=Deathtanz0_Tiles, size=4896, tile=512, rowsize=1224
	palette src=Deathtanz0_Pal, size=32, dst=4

Deathtanz1: @ Graphic 1
	graphic BPP4, src=Deathtanz1_Tiles, size=7584, tile=512, rowsize=1896
	palette src=Deathtanz1_Pal, size=32, dst=4

Deathtanz2: @ Graphic 2
	graphic BPP4, src=Deathtanz2_Tiles, size=7104, tile=512, rowsize=1776
	palette src=Deathtanz2_Pal, size=32, dst=4

Deathtanz3: @ Graphic 3
	graphic BPP4, src=Deathtanz3_Tiles, size=5600, tile=512, rowsize=1400
	palette src=Deathtanz3_Pal, size=32, dst=4

Deathtanz4: @ Graphic 4
	graphic BPP4, src=Deathtanz4_Tiles, size=4928, tile=512, rowsize=1232
	palette src=Deathtanz4_Pal, size=32, dst=4

Deathtanz5: @ Graphic 5
	graphic BPP4, src=Deathtanz5_Tiles, size=3168, tile=512, rowsize=792
	palette src=Deathtanz5_Pal, size=32, dst=4

Deathtanz6: @ Graphic 6
	graphic BPP4, src=Deathtanz6_Tiles, size=6720, tile=512, rowsize=1680
	palette src=Deathtanz6_Pal, size=32, dst=4

Deathtanz7: @ Graphic 7
	graphic BPP4, src=Deathtanz7_Tiles, size=2240, tile=512, rowsize=560
	palette src=Deathtanz7_Pal, size=32, dst=4

Deathtanz8: @ Graphic 8
	graphic BPP4, src=Deathtanz8_Tiles, size=3328, tile=512, rowsize=832
	palette src=Deathtanz8_Pal, size=32, dst=4

Deathtanz9: @ Graphic 9
	graphic BPP4, src=Deathtanz9_Tiles, size=6144, tile=512, rowsize=1536
	palette src=Deathtanz9_Pal, size=32, dst=4

Deathtanz10: @ Graphic 10
	graphic BPP4, src=Deathtanz10_Tiles, size=3072, tile=512, rowsize=768
	palette src=Deathtanz10_Pal, size=32, dst=4

Deathtanz11: @ Graphic 11
	graphic BPP4, src=Deathtanz11_Tiles, size=6336, tile=512, rowsize=1584
	palette src=Deathtanz11_Pal, size=32, dst=4

Deathtanz12: @ Graphic 12
	graphic BPP4, src=Deathtanz12_Tiles, size=3840, tile=512, rowsize=960
	palette src=Deathtanz12_Pal, size=32, dst=4

Deathtanz13: @ Graphic 13
	graphic BPP4, src=Deathtanz13_Tiles, size=4384, tile=512, rowsize=1096
	palette src=Deathtanz13_Pal, size=32, dst=4

Deathtanz14: @ Graphic 14
	graphic BPP4, src=Deathtanz14_Tiles, size=4768, tile=512, rowsize=1192
	palette src=Deathtanz14_Pal, size=32, dst=4

Deathtanz15: @ Graphic 15
	graphic BPP4, src=Deathtanz15_Tiles, size=2784, tile=512, rowsize=696
	palette src=Deathtanz15_Pal, size=32, dst=4

Deathtanz16: @ Graphic 16
	graphic BPP4, src=Deathtanz16_Tiles, size=4256, tile=512, rowsize=1064
	palette src=Deathtanz16_Pal, size=32, dst=4

Deathtanz17: @ Graphic 17
	graphic BPP4, src=Deathtanz17_Tiles, size=5344, tile=512, rowsize=1336
	palette src=Deathtanz17_Pal, size=32, dst=4

Deathtanz0_Tiles: .incbin "sprites/chara/deathtanz/sheet/0.4bpp"
Deathtanz0_Pal: .incbin "sprites/chara/deathtanz/sheet/0.gbapal"

Deathtanz1_Tiles: .incbin "sprites/chara/deathtanz/sheet/1.4bpp"
Deathtanz1_Pal: .incbin "sprites/chara/deathtanz/sheet/1.gbapal"

Deathtanz2_Tiles: .incbin "sprites/chara/deathtanz/sheet/2.4bpp"
Deathtanz2_Pal: .incbin "sprites/chara/deathtanz/sheet/2.gbapal"

Deathtanz3_Tiles: .incbin "sprites/chara/deathtanz/sheet/3.4bpp"
Deathtanz3_Pal: .incbin "sprites/chara/deathtanz/sheet/3.gbapal"

Deathtanz4_Tiles: .incbin "sprites/chara/deathtanz/sheet/4.4bpp"
Deathtanz4_Pal: .incbin "sprites/chara/deathtanz/sheet/4.gbapal"

Deathtanz5_Tiles: .incbin "sprites/chara/deathtanz/sheet/5.4bpp"
Deathtanz5_Pal: .incbin "sprites/chara/deathtanz/sheet/5.gbapal"

Deathtanz6_Tiles: .incbin "sprites/chara/deathtanz/sheet/6.4bpp"
Deathtanz6_Pal: .incbin "sprites/chara/deathtanz/sheet/6.gbapal"

Deathtanz7_Tiles: .incbin "sprites/chara/deathtanz/sheet/7.4bpp"
Deathtanz7_Pal: .incbin "sprites/chara/deathtanz/sheet/7.gbapal"

Deathtanz8_Tiles: .incbin "sprites/chara/deathtanz/sheet/8.4bpp"
Deathtanz8_Pal: .incbin "sprites/chara/deathtanz/sheet/8.gbapal"

Deathtanz9_Tiles: .incbin "sprites/chara/deathtanz/sheet/9.4bpp"
Deathtanz9_Pal: .incbin "sprites/chara/deathtanz/sheet/9.gbapal"

Deathtanz10_Tiles: .incbin "sprites/chara/deathtanz/sheet/10.4bpp"
Deathtanz10_Pal: .incbin "sprites/chara/deathtanz/sheet/10.gbapal"

Deathtanz11_Tiles: .incbin "sprites/chara/deathtanz/sheet/11.4bpp"
Deathtanz11_Pal: .incbin "sprites/chara/deathtanz/sheet/11.gbapal"

Deathtanz12_Tiles: .incbin "sprites/chara/deathtanz/sheet/12.4bpp"
Deathtanz12_Pal: .incbin "sprites/chara/deathtanz/sheet/12.gbapal"

Deathtanz13_Tiles: .incbin "sprites/chara/deathtanz/sheet/13.4bpp"
Deathtanz13_Pal: .incbin "sprites/chara/deathtanz/sheet/13.gbapal"

Deathtanz14_Tiles: .incbin "sprites/chara/deathtanz/sheet/14.4bpp"
Deathtanz14_Pal: .incbin "sprites/chara/deathtanz/sheet/14.gbapal"

Deathtanz15_Tiles: .incbin "sprites/chara/deathtanz/sheet/15.4bpp"
Deathtanz15_Pal: .incbin "sprites/chara/deathtanz/sheet/15.gbapal"

Deathtanz16_Tiles: .incbin "sprites/chara/deathtanz/sheet/16.4bpp"
Deathtanz16_Pal: .incbin "sprites/chara/deathtanz/sheet/16.gbapal"

Deathtanz17_Tiles: .incbin "sprites/chara/deathtanz/sheet/17.4bpp"
Deathtanz17_Pal: .incbin "sprites/chara/deathtanz/sheet/17.gbapal"
