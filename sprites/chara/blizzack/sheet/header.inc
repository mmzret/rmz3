.balign 4, 0

.global gCharaGraphics_blizzack
gCharaGraphics_blizzack:
Blizzack0: @ Graphic 0
	graphic BPP4, src=Blizzack0_Tiles, size=1376, tile=512, rowsize=344
	palette src=Blizzack0_Pal, size=32, dst=4

Blizzack1: @ Graphic 1
	graphic BPP4, src=Blizzack1_Tiles, size=1600, tile=512, rowsize=400
	palette src=Blizzack1_Pal, size=32, dst=4

Blizzack2: @ Graphic 2
	graphic BPP4, src=Blizzack2_Tiles, size=1216, tile=512, rowsize=304
	palette src=Blizzack2_Pal, size=32, dst=4

Blizzack3: @ Graphic 3
	graphic BPP4, src=Blizzack3_Tiles, size=1024, tile=512, rowsize=256
	palette src=Blizzack3_Pal, size=32, dst=4

Blizzack4: @ Graphic 4
	graphic BPP4, src=Blizzack4_Tiles, size=1216, tile=512, rowsize=304
	palette src=Blizzack4_Pal, size=32, dst=4

Blizzack5: @ Graphic 5
	graphic BPP4, src=Blizzack5_Tiles, size=1216, tile=512, rowsize=304
	palette src=Blizzack5_Pal, size=32, dst=4

Blizzack6: @ Graphic 6
	graphic BPP4, src=Blizzack6_Tiles, size=1408, tile=512, rowsize=352
	palette src=Blizzack6_Pal, size=32, dst=4

Blizzack7: @ Graphic 7
	graphic BPP4, src=Blizzack7_Tiles, size=1632, tile=512, rowsize=408
	palette src=Blizzack7_Pal, size=32, dst=4

Blizzack8: @ Graphic 8
	graphic BPP4, src=Blizzack8_Tiles, size=1440, tile=512, rowsize=360
	palette src=Blizzack8_Pal, size=32, dst=4

Blizzack9: @ Graphic 9
	graphic BPP4, src=Blizzack9_Tiles, size=1344, tile=512, rowsize=336
	palette src=Blizzack9_Pal, size=32, dst=4

Blizzack10: @ Graphic 10
	graphic BPP4, src=Blizzack10_Tiles, size=1536, tile=512, rowsize=384
	palette src=Blizzack10_Pal, size=32, dst=4

Blizzack11: @ Graphic 11
	graphic BPP4, src=Blizzack11_Tiles, size=1376, tile=512, rowsize=344
	palette src=Blizzack11_Pal, size=32, dst=4

Blizzack12: @ Graphic 12
	graphic BPP4, src=Blizzack12_Tiles, size=1504, tile=512, rowsize=376
	palette src=Blizzack12_Pal, size=32, dst=4

Blizzack13: @ Graphic 13
	graphic BPP4, src=Blizzack13_Tiles, size=1280, tile=512, rowsize=320
	palette src=Blizzack13_Pal, size=32, dst=4

Blizzack14: @ Graphic 14
	graphic BPP4, src=Blizzack14_Tiles, size=1280, tile=512, rowsize=320
	palette src=Blizzack14_Pal, size=32, dst=4

Blizzack15: @ Graphic 15
	graphic BPP4, src=Blizzack15_Tiles, size=1568, tile=512, rowsize=392
	palette src=Blizzack15_Pal, size=32, dst=4

Blizzack16: @ Graphic 16
	graphic BPP4, src=Blizzack16_Tiles, size=1856, tile=512, rowsize=464
	palette src=Blizzack16_Pal, size=32, dst=4

Blizzack17: @ Graphic 17
	graphic BPP4, src=Blizzack17_Tiles, size=1440, tile=512, rowsize=360
	palette src=Blizzack17_Pal, size=32, dst=4

Blizzack18: @ Graphic 18
	graphic BPP4, src=Blizzack18_Tiles, size=1472, tile=512, rowsize=368
	palette src=Blizzack18_Pal, size=32, dst=4

Blizzack19: @ Graphic 19
	graphic BPP4, src=Blizzack19_Tiles, size=1280, tile=512, rowsize=320
	palette src=Blizzack19_Pal, size=32, dst=4

Blizzack20: @ Graphic 20
	graphic BPP4, src=Blizzack20_Tiles, size=1024, tile=512, rowsize=256
	palette src=Blizzack20_Pal, size=32, dst=4

Blizzack21: @ Graphic 21
	graphic BPP4, src=Blizzack21_Tiles, size=1408, tile=512, rowsize=352
	palette src=Blizzack21_Pal, size=32, dst=4

Blizzack22: @ Graphic 22
	graphic BPP4, src=Blizzack22_Tiles, size=1280, tile=512, rowsize=320
	palette src=Blizzack22_Pal, size=32, dst=4

Blizzack23: @ Graphic 23
	graphic BPP4, src=Blizzack23_Tiles, size=1184, tile=512, rowsize=296
	palette src=Blizzack23_Pal, size=32, dst=4

Blizzack24: @ Graphic 24
	graphic BPP4, src=Blizzack24_Tiles, size=1376, tile=512, rowsize=344
	palette src=Blizzack24_Pal, size=32, dst=4

Blizzack25: @ Graphic 25
	graphic BPP4, src=Blizzack25_Tiles, size=1664, tile=512, rowsize=416
	palette src=Blizzack25_Pal, size=32, dst=4

Blizzack26: @ Graphic 26
	graphic BPP4, src=Blizzack26_Tiles, size=1472, tile=512, rowsize=368
	palette src=Blizzack26_Pal, size=32, dst=4

Blizzack27: @ Graphic 27
	graphic BPP4, src=Blizzack27_Tiles, size=1664, tile=512, rowsize=416
	palette src=Blizzack27_Pal, size=32, dst=4

Blizzack28: @ Graphic 28
	graphic BPP4, src=Blizzack28_Tiles, size=1408, tile=512, rowsize=352
	palette src=Blizzack28_Pal, size=32, dst=4

Blizzack0_Tiles: .incbin "sprites/chara/blizzack/sheet/0.4bpp"
Blizzack0_Pal: .incbin "sprites/chara/blizzack/sheet/0.gbapal"

Blizzack1_Tiles: .incbin "sprites/chara/blizzack/sheet/1.4bpp"
Blizzack1_Pal: .incbin "sprites/chara/blizzack/sheet/1.gbapal"

Blizzack2_Tiles: .incbin "sprites/chara/blizzack/sheet/2.4bpp"
Blizzack2_Pal: .incbin "sprites/chara/blizzack/sheet/2.gbapal"

Blizzack3_Tiles: .incbin "sprites/chara/blizzack/sheet/3.4bpp"
Blizzack3_Pal: .incbin "sprites/chara/blizzack/sheet/3.gbapal"

Blizzack4_Tiles: .incbin "sprites/chara/blizzack/sheet/4.4bpp"
Blizzack4_Pal: .incbin "sprites/chara/blizzack/sheet/4.gbapal"

Blizzack5_Tiles: .incbin "sprites/chara/blizzack/sheet/5.4bpp"
Blizzack5_Pal: .incbin "sprites/chara/blizzack/sheet/5.gbapal"

Blizzack6_Tiles: .incbin "sprites/chara/blizzack/sheet/6.4bpp"
Blizzack6_Pal: .incbin "sprites/chara/blizzack/sheet/6.gbapal"

Blizzack7_Tiles: .incbin "sprites/chara/blizzack/sheet/7.4bpp"
Blizzack7_Pal: .incbin "sprites/chara/blizzack/sheet/7.gbapal"

Blizzack8_Tiles: .incbin "sprites/chara/blizzack/sheet/8.4bpp"
Blizzack8_Pal: .incbin "sprites/chara/blizzack/sheet/8.gbapal"

Blizzack9_Tiles: .incbin "sprites/chara/blizzack/sheet/9.4bpp"
Blizzack9_Pal: .incbin "sprites/chara/blizzack/sheet/9.gbapal"

Blizzack10_Tiles: .incbin "sprites/chara/blizzack/sheet/10.4bpp"
Blizzack10_Pal: .incbin "sprites/chara/blizzack/sheet/10.gbapal"

Blizzack11_Tiles: .incbin "sprites/chara/blizzack/sheet/11.4bpp"
Blizzack11_Pal: .incbin "sprites/chara/blizzack/sheet/11.gbapal"

Blizzack12_Tiles: .incbin "sprites/chara/blizzack/sheet/12.4bpp"
Blizzack12_Pal: .incbin "sprites/chara/blizzack/sheet/12.gbapal"

Blizzack13_Tiles: .incbin "sprites/chara/blizzack/sheet/13.4bpp"
Blizzack13_Pal: .incbin "sprites/chara/blizzack/sheet/13.gbapal"

Blizzack14_Tiles: .incbin "sprites/chara/blizzack/sheet/14.4bpp"
Blizzack14_Pal: .incbin "sprites/chara/blizzack/sheet/14.gbapal"

Blizzack15_Tiles: .incbin "sprites/chara/blizzack/sheet/15.4bpp"
Blizzack15_Pal: .incbin "sprites/chara/blizzack/sheet/15.gbapal"

Blizzack16_Tiles: .incbin "sprites/chara/blizzack/sheet/16.4bpp"
Blizzack16_Pal: .incbin "sprites/chara/blizzack/sheet/16.gbapal"

Blizzack17_Tiles: .incbin "sprites/chara/blizzack/sheet/17.4bpp"
Blizzack17_Pal: .incbin "sprites/chara/blizzack/sheet/17.gbapal"

Blizzack18_Tiles: .incbin "sprites/chara/blizzack/sheet/18.4bpp"
Blizzack18_Pal: .incbin "sprites/chara/blizzack/sheet/18.gbapal"

Blizzack19_Tiles: .incbin "sprites/chara/blizzack/sheet/19.4bpp"
Blizzack19_Pal: .incbin "sprites/chara/blizzack/sheet/19.gbapal"

Blizzack20_Tiles: .incbin "sprites/chara/blizzack/sheet/20.4bpp"
Blizzack20_Pal: .incbin "sprites/chara/blizzack/sheet/20.gbapal"

Blizzack21_Tiles: .incbin "sprites/chara/blizzack/sheet/21.4bpp"
Blizzack21_Pal: .incbin "sprites/chara/blizzack/sheet/21.gbapal"

Blizzack22_Tiles: .incbin "sprites/chara/blizzack/sheet/22.4bpp"
Blizzack22_Pal: .incbin "sprites/chara/blizzack/sheet/22.gbapal"

Blizzack23_Tiles: .incbin "sprites/chara/blizzack/sheet/23.4bpp"
Blizzack23_Pal: .incbin "sprites/chara/blizzack/sheet/23.gbapal"

Blizzack24_Tiles: .incbin "sprites/chara/blizzack/sheet/24.4bpp"
Blizzack24_Pal: .incbin "sprites/chara/blizzack/sheet/24.gbapal"

Blizzack25_Tiles: .incbin "sprites/chara/blizzack/sheet/25.4bpp"
Blizzack25_Pal: .incbin "sprites/chara/blizzack/sheet/25.gbapal"

Blizzack26_Tiles: .incbin "sprites/chara/blizzack/sheet/26.4bpp"
Blizzack26_Pal: .incbin "sprites/chara/blizzack/sheet/26.gbapal"

Blizzack27_Tiles: .incbin "sprites/chara/blizzack/sheet/27.4bpp"
Blizzack27_Pal: .incbin "sprites/chara/blizzack/sheet/27.gbapal"

Blizzack28_Tiles: .incbin "sprites/chara/blizzack/sheet/28.4bpp"
Blizzack28_Pal: .incbin "sprites/chara/blizzack/sheet/28.gbapal"
