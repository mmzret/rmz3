.balign 4, 0

.global gCharaGraphics_ciel
gCharaGraphics_ciel:
Ciel0: @ Graphic 0
	graphic BPP4, src=Ciel0_Tiles, size=832, tile=512, rowsize=208
	palette src=Ciel0_Pal, size=32, dst=4

Ciel1: @ Graphic 1
	graphic BPP4, src=Ciel1_Tiles, size=992, tile=512, rowsize=248
	palette src=Ciel1_Pal, size=32, dst=4

Ciel2: @ Graphic 2
	graphic BPP4, src=Ciel2_Tiles, size=960, tile=512, rowsize=240
	palette src=Ciel2_Pal, size=32, dst=4

Ciel3: @ Graphic 3
	graphic BPP4, src=Ciel3_Tiles, size=960, tile=512, rowsize=240
	palette src=Ciel3_Pal, size=32, dst=4

Ciel4: @ Graphic 4
	graphic BPP4, src=Ciel4_Tiles, size=1024, tile=512, rowsize=256
	palette src=Ciel4_Pal, size=32, dst=4

Ciel5: @ Graphic 5
	graphic BPP4, src=Ciel5_Tiles, size=608, tile=512, rowsize=152
	palette src=Ciel5_Pal, size=32, dst=4

Ciel6: @ Graphic 6
	graphic BPP4, src=Ciel6_Tiles, size=960, tile=512, rowsize=240
	palette src=Ciel6_Pal, size=32, dst=4

Ciel7: @ Graphic 7
	graphic BPP4, src=Ciel7_Tiles, size=832, tile=512, rowsize=208
	palette src=Ciel7_Pal, size=32, dst=4

Ciel8: @ Graphic 8
	graphic BPP4, src=Ciel8_Tiles, size=704, tile=512, rowsize=176
	palette src=Ciel8_Pal, size=32, dst=4

Ciel9: @ Graphic 9
	graphic BPP4, src=Ciel9_Tiles, size=800, tile=512, rowsize=200
	palette src=Ciel9_Pal, size=32, dst=4

Ciel10: @ Graphic 10
	graphic BPP4, src=Ciel10_Tiles, size=576, tile=512, rowsize=144
	palette src=Ciel10_Pal, size=32, dst=4

Ciel11: @ Graphic 11
	graphic BPP4, src=Ciel11_Tiles, size=928, tile=512, rowsize=232
	palette src=Ciel11_Pal, size=32, dst=4

Ciel12: @ Graphic 12
	graphic BPP4, src=Ciel12_Tiles, size=928, tile=512, rowsize=232
	palette src=Ciel12_Pal, size=32, dst=4

Ciel13: @ Graphic 13
	graphic BPP4, src=Ciel13_Tiles, size=768, tile=512, rowsize=192
	palette src=Ciel13_Pal, size=32, dst=4

Ciel14: @ Graphic 14
	graphic BPP4, src=Ciel14_Tiles, size=768, tile=512, rowsize=192
	palette src=Ciel14_Pal, size=32, dst=4

Ciel15: @ Graphic 15
	graphic BPP4, src=Ciel15_Tiles, size=960, tile=512, rowsize=240
	palette src=Ciel15_Pal, size=32, dst=4

Ciel16: @ Graphic 16
	graphic BPP4, src=Ciel16_Tiles, size=448, tile=512, rowsize=112
	palette src=Ciel16_Pal, size=32, dst=4

Ciel17: @ Graphic 17
	graphic BPP4, src=Ciel17_Tiles, size=832, tile=512, rowsize=208
	palette src=Ciel17_Pal, size=32, dst=4

Ciel0_Tiles: .incbin "sprites/chara/ciel/sheet/0.4bpp"
Ciel0_Pal: .incbin "sprites/chara/ciel/sheet/0.gbapal"

Ciel1_Tiles: .incbin "sprites/chara/ciel/sheet/1.4bpp"
Ciel1_Pal: .incbin "sprites/chara/ciel/sheet/1.gbapal"

Ciel2_Tiles: .incbin "sprites/chara/ciel/sheet/2.4bpp"
Ciel2_Pal: .incbin "sprites/chara/ciel/sheet/2.gbapal"

Ciel3_Tiles: .incbin "sprites/chara/ciel/sheet/3.4bpp"
Ciel3_Pal: .incbin "sprites/chara/ciel/sheet/3.gbapal"

Ciel4_Tiles: .incbin "sprites/chara/ciel/sheet/4.4bpp"
Ciel4_Pal: .incbin "sprites/chara/ciel/sheet/4.gbapal"

Ciel5_Tiles: .incbin "sprites/chara/ciel/sheet/5.4bpp"
Ciel5_Pal: .incbin "sprites/chara/ciel/sheet/5.gbapal"

Ciel6_Tiles: .incbin "sprites/chara/ciel/sheet/6.4bpp"
Ciel6_Pal: .incbin "sprites/chara/ciel/sheet/6.gbapal"

Ciel7_Tiles: .incbin "sprites/chara/ciel/sheet/7.4bpp"
Ciel7_Pal: .incbin "sprites/chara/ciel/sheet/7.gbapal"

Ciel8_Tiles: .incbin "sprites/chara/ciel/sheet/8.4bpp"
Ciel8_Pal: .incbin "sprites/chara/ciel/sheet/8.gbapal"

Ciel9_Tiles: .incbin "sprites/chara/ciel/sheet/9.4bpp"
Ciel9_Pal: .incbin "sprites/chara/ciel/sheet/9.gbapal"

Ciel10_Tiles: .incbin "sprites/chara/ciel/sheet/10.4bpp"
Ciel10_Pal: .incbin "sprites/chara/ciel/sheet/10.gbapal"

Ciel11_Tiles: .incbin "sprites/chara/ciel/sheet/11.4bpp"
Ciel11_Pal: .incbin "sprites/chara/ciel/sheet/11.gbapal"

Ciel12_Tiles: .incbin "sprites/chara/ciel/sheet/12.4bpp"
Ciel12_Pal: .incbin "sprites/chara/ciel/sheet/12.gbapal"

Ciel13_Tiles: .incbin "sprites/chara/ciel/sheet/13.4bpp"
Ciel13_Pal: .incbin "sprites/chara/ciel/sheet/13.gbapal"

Ciel14_Tiles: .incbin "sprites/chara/ciel/sheet/14.4bpp"
Ciel14_Pal: .incbin "sprites/chara/ciel/sheet/14.gbapal"

Ciel15_Tiles: .incbin "sprites/chara/ciel/sheet/15.4bpp"
Ciel15_Pal: .incbin "sprites/chara/ciel/sheet/15.gbapal"

Ciel16_Tiles: .incbin "sprites/chara/ciel/sheet/16.4bpp"
Ciel16_Pal: .incbin "sprites/chara/ciel/sheet/16.gbapal"

Ciel17_Tiles: .incbin "sprites/chara/ciel/sheet/17.4bpp"
Ciel17_Pal: .incbin "sprites/chara/ciel/sheet/17.gbapal"
