.balign 4, 0

.global gCharaGraphics_leviathan
gCharaGraphics_leviathan:
Leviathan0: @ Graphic 0
	graphic BPP4, src=Leviathan0_Tiles, size=736, tile=512, rowsize=184
	palette src=Leviathan0_Pal, size=32, dst=4

Leviathan1: @ Graphic 1
	graphic BPP4, src=Leviathan1_Tiles, size=1632, tile=512, rowsize=408
	palette src=Leviathan1_Pal, size=32, dst=4

Leviathan2: @ Graphic 2
	graphic BPP4, src=Leviathan2_Tiles, size=1216, tile=512, rowsize=304
	palette src=Leviathan2_Pal, size=32, dst=4

Leviathan3: @ Graphic 3
	graphic BPP4, src=Leviathan3_Tiles, size=1088, tile=512, rowsize=272
	palette src=Leviathan3_Pal, size=32, dst=4

Leviathan4: @ Graphic 4
	graphic BPP4, src=Leviathan4_Tiles, size=1088, tile=512, rowsize=272
	palette src=Leviathan4_Pal, size=32, dst=4

Leviathan5: @ Graphic 5
	graphic BPP4, src=Leviathan5_Tiles, size=1536, tile=512, rowsize=384
	palette src=Leviathan5_Pal, size=32, dst=4

Leviathan6: @ Graphic 6
	graphic BPP4, src=Leviathan6_Tiles, size=1824, tile=512, rowsize=456
	palette src=Leviathan6_Pal, size=32, dst=4

Leviathan7: @ Graphic 7
	graphic BPP4, src=Leviathan7_Tiles, size=1856, tile=512, rowsize=464
	palette src=Leviathan7_Pal, size=32, dst=4

Leviathan8: @ Graphic 8
	graphic BPP4, src=Leviathan8_Tiles, size=1728, tile=512, rowsize=432
	palette src=Leviathan8_Pal, size=32, dst=4

Leviathan9: @ Graphic 9
	graphic BPP4, src=Leviathan9_Tiles, size=1728, tile=512, rowsize=432
	palette src=Leviathan9_Pal, size=32, dst=4

Leviathan10: @ Graphic 10
	graphic BPP4, src=Leviathan10_Tiles, size=1152, tile=512, rowsize=288
	palette src=Leviathan10_Pal, size=32, dst=4

Leviathan11: @ Graphic 11
	graphic BPP4, src=Leviathan11_Tiles, size=1024, tile=512, rowsize=256
	palette src=Leviathan11_Pal, size=32, dst=4

Leviathan12: @ Graphic 12
	graphic BPP4, src=Leviathan12_Tiles, size=1920, tile=512, rowsize=480
	palette src=Leviathan12_Pal, size=32, dst=4

Leviathan13: @ Graphic 13
	graphic BPP4, src=Leviathan13_Tiles, size=1120, tile=512, rowsize=280
	palette src=Leviathan13_Pal, size=32, dst=4

Leviathan14: @ Graphic 14
	graphic BPP4, src=Leviathan14_Tiles, size=1408, tile=512, rowsize=352
	palette src=Leviathan14_Pal, size=32, dst=4

Leviathan15: @ Graphic 15
	graphic BPP4, src=Leviathan15_Tiles, size=1568, tile=512, rowsize=392
	palette src=Leviathan15_Pal, size=32, dst=4

Leviathan16: @ Graphic 16
	graphic BPP4, src=Leviathan16_Tiles, size=1248, tile=512, rowsize=312
	palette src=Leviathan16_Pal, size=32, dst=4

Leviathan17: @ Graphic 17
	graphic BPP4, src=Leviathan17_Tiles, size=1664, tile=512, rowsize=416
	palette src=Leviathan17_Pal, size=32, dst=4

Leviathan18: @ Graphic 18
	graphic BPP4, src=Leviathan18_Tiles, size=1120, tile=512, rowsize=280
	palette src=Leviathan18_Pal, size=32, dst=4

Leviathan19: @ Graphic 19
	graphic BPP4, src=Leviathan19_Tiles, size=1632, tile=512, rowsize=408
	palette src=Leviathan19_Pal, size=32, dst=4

Leviathan20: @ Graphic 20
	graphic BPP4, src=Leviathan20_Tiles, size=1824, tile=512, rowsize=456
	palette src=Leviathan20_Pal, size=32, dst=4

Leviathan21: @ Graphic 21
	graphic BPP4, src=Leviathan21_Tiles, size=2048, tile=512, rowsize=512
	palette src=Leviathan21_Pal, size=32, dst=4

Leviathan22: @ Graphic 22
	graphic BPP4, src=Leviathan22_Tiles, size=2272, tile=512, rowsize=568
	palette src=Leviathan22_Pal, size=32, dst=4

Leviathan23: @ Graphic 23
	graphic BPP4, src=Leviathan23_Tiles, size=2528, tile=512, rowsize=632
	palette src=Leviathan23_Pal, size=32, dst=4

Leviathan24: @ Graphic 24
	graphic BPP4, src=Leviathan24_Tiles, size=1728, tile=512, rowsize=432
	palette src=Leviathan24_Pal, size=32, dst=4

Leviathan25: @ Graphic 25
	graphic BPP4, src=Leviathan25_Tiles, size=640, tile=512, rowsize=160
	palette src=Leviathan25_Pal, size=32, dst=4

Leviathan26: @ Graphic 26
	graphic BPP4, src=Leviathan26_Tiles, size=1216, tile=512, rowsize=304
	palette src=Leviathan26_Pal, size=32, dst=4

Leviathan27: @ Graphic 27
	graphic BPP4, src=Leviathan27_Tiles, size=1568, tile=512, rowsize=392
	palette src=Leviathan27_Pal, size=32, dst=4

Leviathan28: @ Graphic 28
	graphic BPP4, src=Leviathan28_Tiles, size=768, tile=512, rowsize=192
	palette src=Leviathan28_Pal, size=32, dst=4

Leviathan0_Tiles: .incbin "sprites/chara/leviathan/sheet/0.4bpp"
Leviathan0_Pal: .incbin "sprites/chara/leviathan/sheet/0.gbapal"

Leviathan1_Tiles: .incbin "sprites/chara/leviathan/sheet/1.4bpp"
Leviathan1_Pal: .incbin "sprites/chara/leviathan/sheet/1.gbapal"

Leviathan2_Tiles: .incbin "sprites/chara/leviathan/sheet/2.4bpp"
Leviathan2_Pal: .incbin "sprites/chara/leviathan/sheet/2.gbapal"

Leviathan3_Tiles: .incbin "sprites/chara/leviathan/sheet/3.4bpp"
Leviathan3_Pal: .incbin "sprites/chara/leviathan/sheet/3.gbapal"

Leviathan4_Tiles: .incbin "sprites/chara/leviathan/sheet/4.4bpp"
Leviathan4_Pal: .incbin "sprites/chara/leviathan/sheet/4.gbapal"

Leviathan5_Tiles: .incbin "sprites/chara/leviathan/sheet/5.4bpp"
Leviathan5_Pal: .incbin "sprites/chara/leviathan/sheet/5.gbapal"

Leviathan6_Tiles: .incbin "sprites/chara/leviathan/sheet/6.4bpp"
Leviathan6_Pal: .incbin "sprites/chara/leviathan/sheet/6.gbapal"

Leviathan7_Tiles: .incbin "sprites/chara/leviathan/sheet/7.4bpp"
Leviathan7_Pal: .incbin "sprites/chara/leviathan/sheet/7.gbapal"

Leviathan8_Tiles: .incbin "sprites/chara/leviathan/sheet/8.4bpp"
Leviathan8_Pal: .incbin "sprites/chara/leviathan/sheet/8.gbapal"

Leviathan9_Tiles: .incbin "sprites/chara/leviathan/sheet/9.4bpp"
Leviathan9_Pal: .incbin "sprites/chara/leviathan/sheet/9.gbapal"

Leviathan10_Tiles: .incbin "sprites/chara/leviathan/sheet/10.4bpp"
Leviathan10_Pal: .incbin "sprites/chara/leviathan/sheet/10.gbapal"

Leviathan11_Tiles: .incbin "sprites/chara/leviathan/sheet/11.4bpp"
Leviathan11_Pal: .incbin "sprites/chara/leviathan/sheet/11.gbapal"

Leviathan12_Tiles: .incbin "sprites/chara/leviathan/sheet/12.4bpp"
Leviathan12_Pal: .incbin "sprites/chara/leviathan/sheet/12.gbapal"

Leviathan13_Tiles: .incbin "sprites/chara/leviathan/sheet/13.4bpp"
Leviathan13_Pal: .incbin "sprites/chara/leviathan/sheet/13.gbapal"

Leviathan14_Tiles: .incbin "sprites/chara/leviathan/sheet/14.4bpp"
Leviathan14_Pal: .incbin "sprites/chara/leviathan/sheet/14.gbapal"

Leviathan15_Tiles: .incbin "sprites/chara/leviathan/sheet/15.4bpp"
Leviathan15_Pal: .incbin "sprites/chara/leviathan/sheet/15.gbapal"

Leviathan16_Tiles: .incbin "sprites/chara/leviathan/sheet/16.4bpp"
Leviathan16_Pal: .incbin "sprites/chara/leviathan/sheet/16.gbapal"

Leviathan17_Tiles: .incbin "sprites/chara/leviathan/sheet/17.4bpp"
Leviathan17_Pal: .incbin "sprites/chara/leviathan/sheet/17.gbapal"

Leviathan18_Tiles: .incbin "sprites/chara/leviathan/sheet/18.4bpp"
Leviathan18_Pal: .incbin "sprites/chara/leviathan/sheet/18.gbapal"

Leviathan19_Tiles: .incbin "sprites/chara/leviathan/sheet/19.4bpp"
Leviathan19_Pal: .incbin "sprites/chara/leviathan/sheet/19.gbapal"

Leviathan20_Tiles: .incbin "sprites/chara/leviathan/sheet/20.4bpp"
Leviathan20_Pal: .incbin "sprites/chara/leviathan/sheet/20.gbapal"

Leviathan21_Tiles: .incbin "sprites/chara/leviathan/sheet/21.4bpp"
Leviathan21_Pal: .incbin "sprites/chara/leviathan/sheet/21.gbapal"

Leviathan22_Tiles: .incbin "sprites/chara/leviathan/sheet/22.4bpp"
Leviathan22_Pal: .incbin "sprites/chara/leviathan/sheet/22.gbapal"

Leviathan23_Tiles: .incbin "sprites/chara/leviathan/sheet/23.4bpp"
Leviathan23_Pal: .incbin "sprites/chara/leviathan/sheet/23.gbapal"

Leviathan24_Tiles: .incbin "sprites/chara/leviathan/sheet/24.4bpp"
Leviathan24_Pal: .incbin "sprites/chara/leviathan/sheet/24.gbapal"

Leviathan25_Tiles: .incbin "sprites/chara/leviathan/sheet/25.4bpp"
Leviathan25_Pal: .incbin "sprites/chara/leviathan/sheet/25.gbapal"

Leviathan26_Tiles: .incbin "sprites/chara/leviathan/sheet/26.4bpp"
Leviathan26_Pal: .incbin "sprites/chara/leviathan/sheet/26.gbapal"

Leviathan27_Tiles: .incbin "sprites/chara/leviathan/sheet/27.4bpp"
Leviathan27_Pal: .incbin "sprites/chara/leviathan/sheet/27.gbapal"

Leviathan28_Tiles: .incbin "sprites/chara/leviathan/sheet/28.4bpp"
Leviathan28_Pal: .incbin "sprites/chara/leviathan/sheet/28.gbapal"
