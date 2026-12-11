.balign 4, 0

.global gCharaGraphics_phantom
gCharaGraphics_phantom:
Phantom0: @ Graphic 0
	graphic BPP4, src=Phantom0_Tiles, size=1248, tile=512, rowsize=312
	palette src=Phantom0_Pal, size=32, dst=4

Phantom1: @ Graphic 1
	graphic BPP4, src=Phantom1_Tiles, size=1376, tile=512, rowsize=344
	palette src=Phantom1_Pal, size=32, dst=4

Phantom2: @ Graphic 2
	graphic BPP4, src=Phantom2_Tiles, size=1152, tile=512, rowsize=288
	palette src=Phantom2_Pal, size=32, dst=4

Phantom3: @ Graphic 3
	graphic BPP4, src=Phantom3_Tiles, size=1856, tile=512, rowsize=464
	palette src=Phantom3_Pal, size=32, dst=4

Phantom4: @ Graphic 4
	graphic BPP4, src=Phantom4_Tiles, size=1472, tile=512, rowsize=368
	palette src=Phantom4_Pal, size=32, dst=4

Phantom5: @ Graphic 5
	graphic BPP4, src=Phantom5_Tiles, size=1856, tile=512, rowsize=464
	palette src=Phantom5_Pal, size=32, dst=4

Phantom6: @ Graphic 6
	graphic BPP4, src=Phantom6_Tiles, size=960, tile=512, rowsize=240
	palette src=Phantom6_Pal, size=32, dst=4

Phantom7: @ Graphic 7
	graphic BPP4, src=Phantom7_Tiles, size=1184, tile=512, rowsize=296
	palette src=Phantom7_Pal, size=32, dst=4

Phantom8: @ Graphic 8
	graphic BPP4, src=Phantom8_Tiles, size=1632, tile=512, rowsize=408
	palette src=Phantom8_Pal, size=32, dst=4

Phantom9: @ Graphic 9
	graphic BPP4, src=Phantom9_Tiles, size=1920, tile=512, rowsize=480
	palette src=Phantom9_Pal, size=32, dst=4

Phantom10: @ Graphic 10
	graphic BPP4, src=Phantom10_Tiles, size=1824, tile=512, rowsize=456
	palette src=Phantom10_Pal, size=32, dst=4

Phantom11: @ Graphic 11
	graphic BPP4, src=Phantom11_Tiles, size=1440, tile=512, rowsize=360
	palette src=Phantom11_Pal, size=32, dst=4

Phantom12: @ Graphic 12
	graphic BPP4, src=Phantom12_Tiles, size=1120, tile=512, rowsize=280
	palette src=Phantom12_Pal, size=32, dst=4

Phantom13: @ Graphic 13
	graphic BPP4, src=Phantom13_Tiles, size=960, tile=512, rowsize=240
	palette src=Phantom13_Pal, size=32, dst=4

Phantom14: @ Graphic 14
	graphic BPP4, src=Phantom14_Tiles, size=1312, tile=512, rowsize=328
	palette src=Phantom14_Pal, size=32, dst=4

Phantom15: @ Graphic 15
	graphic BPP4, src=Phantom15_Tiles, size=2048, tile=512, rowsize=512
	palette src=Phantom15_Pal, size=32, dst=4

Phantom16: @ Graphic 16
	graphic BPP4, src=Phantom16_Tiles, size=1760, tile=512, rowsize=440
	palette src=Phantom16_Pal, size=32, dst=4

Phantom17: @ Graphic 17
	graphic BPP4, src=Phantom17_Tiles, size=1952, tile=512, rowsize=488
	palette src=Phantom17_Pal, size=32, dst=4

Phantom18: @ Graphic 18
	graphic BPP4, src=Phantom18_Tiles, size=1216, tile=512, rowsize=304
	palette src=Phantom18_Pal, size=32, dst=4

Phantom19: @ Graphic 19
	graphic BPP4, src=Phantom19_Tiles, size=1728, tile=512, rowsize=432
	palette src=Phantom19_Pal, size=32, dst=4

Phantom20: @ Graphic 20
	graphic BPP4, src=Phantom20_Tiles, size=1632, tile=512, rowsize=408
	palette src=Phantom20_Pal, size=32, dst=4

Phantom21: @ Graphic 21
	graphic BPP4, src=Phantom21_Tiles, size=1216, tile=512, rowsize=304
	palette src=Phantom21_Pal, size=32, dst=4

Phantom22: @ Graphic 22
	graphic BPP4, src=Phantom22_Tiles, size=1248, tile=512, rowsize=312
	palette src=Phantom22_Pal, size=32, dst=4

Phantom0_Tiles: .incbin "sprites/chara/phantom/sheet/0.4bpp"
Phantom0_Pal: .incbin "sprites/chara/phantom/sheet/0.gbapal"

Phantom1_Tiles: .incbin "sprites/chara/phantom/sheet/1.4bpp"
Phantom1_Pal: .incbin "sprites/chara/phantom/sheet/1.gbapal"

Phantom2_Tiles: .incbin "sprites/chara/phantom/sheet/2.4bpp"
Phantom2_Pal: .incbin "sprites/chara/phantom/sheet/2.gbapal"

Phantom3_Tiles: .incbin "sprites/chara/phantom/sheet/3.4bpp"
Phantom3_Pal: .incbin "sprites/chara/phantom/sheet/3.gbapal"

Phantom4_Tiles: .incbin "sprites/chara/phantom/sheet/4.4bpp"
Phantom4_Pal: .incbin "sprites/chara/phantom/sheet/4.gbapal"

Phantom5_Tiles: .incbin "sprites/chara/phantom/sheet/5.4bpp"
Phantom5_Pal: .incbin "sprites/chara/phantom/sheet/5.gbapal"

Phantom6_Tiles: .incbin "sprites/chara/phantom/sheet/6.4bpp"
Phantom6_Pal: .incbin "sprites/chara/phantom/sheet/6.gbapal"

Phantom7_Tiles: .incbin "sprites/chara/phantom/sheet/7.4bpp"
Phantom7_Pal: .incbin "sprites/chara/phantom/sheet/7.gbapal"

Phantom8_Tiles: .incbin "sprites/chara/phantom/sheet/8.4bpp"
Phantom8_Pal: .incbin "sprites/chara/phantom/sheet/8.gbapal"

Phantom9_Tiles: .incbin "sprites/chara/phantom/sheet/9.4bpp"
Phantom9_Pal: .incbin "sprites/chara/phantom/sheet/9.gbapal"

Phantom10_Tiles: .incbin "sprites/chara/phantom/sheet/10.4bpp"
Phantom10_Pal: .incbin "sprites/chara/phantom/sheet/10.gbapal"

Phantom11_Tiles: .incbin "sprites/chara/phantom/sheet/11.4bpp"
Phantom11_Pal: .incbin "sprites/chara/phantom/sheet/11.gbapal"

Phantom12_Tiles: .incbin "sprites/chara/phantom/sheet/12.4bpp"
Phantom12_Pal: .incbin "sprites/chara/phantom/sheet/12.gbapal"

Phantom13_Tiles: .incbin "sprites/chara/phantom/sheet/13.4bpp"
Phantom13_Pal: .incbin "sprites/chara/phantom/sheet/13.gbapal"

Phantom14_Tiles: .incbin "sprites/chara/phantom/sheet/14.4bpp"
Phantom14_Pal: .incbin "sprites/chara/phantom/sheet/14.gbapal"

Phantom15_Tiles: .incbin "sprites/chara/phantom/sheet/15.4bpp"
Phantom15_Pal: .incbin "sprites/chara/phantom/sheet/15.gbapal"

Phantom16_Tiles: .incbin "sprites/chara/phantom/sheet/16.4bpp"
Phantom16_Pal: .incbin "sprites/chara/phantom/sheet/16.gbapal"

Phantom17_Tiles: .incbin "sprites/chara/phantom/sheet/17.4bpp"
Phantom17_Pal: .incbin "sprites/chara/phantom/sheet/17.gbapal"

Phantom18_Tiles: .incbin "sprites/chara/phantom/sheet/18.4bpp"
Phantom18_Pal: .incbin "sprites/chara/phantom/sheet/18.gbapal"

Phantom19_Tiles: .incbin "sprites/chara/phantom/sheet/19.4bpp"
Phantom19_Pal: .incbin "sprites/chara/phantom/sheet/19.gbapal"

Phantom20_Tiles: .incbin "sprites/chara/phantom/sheet/20.4bpp"
Phantom20_Pal: .incbin "sprites/chara/phantom/sheet/20.gbapal"

Phantom21_Tiles: .incbin "sprites/chara/phantom/sheet/21.4bpp"
Phantom21_Pal: .incbin "sprites/chara/phantom/sheet/21.gbapal"

Phantom22_Tiles: .incbin "sprites/chara/phantom/sheet/22.4bpp"
Phantom22_Pal: .incbin "sprites/chara/phantom/sheet/22.gbapal"
