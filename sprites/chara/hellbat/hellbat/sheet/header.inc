.balign 4, 0

.global gCharaGraphics_hellbat_hellbat
gCharaGraphics_hellbat_hellbat:
HellbatHellbat0: @ Graphic 0
	graphic BPP4, src=HellbatHellbat0_Tiles, size=1280, tile=512, rowsize=320
	palette src=HellbatHellbat0_Pal, size=32, dst=4

HellbatHellbat1: @ Graphic 1
	graphic BPP4, src=HellbatHellbat1_Tiles, size=2720, tile=512, rowsize=680
	palette src=HellbatHellbat1_Pal, size=32, dst=4

HellbatHellbat2: @ Graphic 2
	graphic BPP4, src=HellbatHellbat2_Tiles, size=3264, tile=512, rowsize=816
	palette src=HellbatHellbat2_Pal, size=32, dst=4

HellbatHellbat3: @ Graphic 3
	graphic BPP4, src=HellbatHellbat3_Tiles, size=3872, tile=512, rowsize=968
	palette src=HellbatHellbat3_Pal, size=32, dst=4

HellbatHellbat4: @ Graphic 4
	graphic BPP4, src=HellbatHellbat4_Tiles, size=4096, tile=512, rowsize=1024
	palette src=HellbatHellbat4_Pal, size=32, dst=4

HellbatHellbat5: @ Graphic 5
	graphic BPP4, src=HellbatHellbat5_Tiles, size=2592, tile=512, rowsize=648
	palette src=HellbatHellbat5_Pal, size=32, dst=4

HellbatHellbat6: @ Graphic 6
	graphic BPP4, src=HellbatHellbat6_Tiles, size=4576, tile=512, rowsize=1144
	palette src=HellbatHellbat6_Pal, size=32, dst=4

HellbatHellbat7: @ Graphic 7
	graphic BPP4, src=HellbatHellbat7_Tiles, size=3328, tile=512, rowsize=832
	palette src=HellbatHellbat7_Pal, size=32, dst=4

HellbatHellbat8: @ Graphic 8
	graphic BPP4, src=HellbatHellbat8_Tiles, size=3040, tile=512, rowsize=760
	palette src=HellbatHellbat8_Pal, size=32, dst=4

HellbatHellbat9: @ Graphic 9
	graphic BPP4, src=HellbatHellbat9_Tiles, size=3552, tile=512, rowsize=888
	palette src=HellbatHellbat9_Pal, size=32, dst=4

HellbatHellbat10: @ Graphic 10
	graphic BPP4, src=HellbatHellbat10_Tiles, size=1664, tile=512, rowsize=416
	palette src=HellbatHellbat10_Pal, size=32, dst=4

HellbatHellbat11: @ Graphic 11
	graphic BPP4, src=HellbatHellbat11_Tiles, size=2624, tile=512, rowsize=656
	palette src=HellbatHellbat11_Pal, size=32, dst=4

HellbatHellbat12: @ Graphic 12
	graphic BPP4, src=HellbatHellbat12_Tiles, size=1824, tile=512, rowsize=456
	palette src=HellbatHellbat12_Pal, size=32, dst=4

HellbatHellbat13: @ Graphic 13
	graphic BPP4, src=HellbatHellbat13_Tiles, size=3392, tile=512, rowsize=848
	palette src=HellbatHellbat13_Pal, size=32, dst=4

HellbatHellbat14: @ Graphic 14
	graphic BPP4, src=HellbatHellbat14_Tiles, size=3744, tile=512, rowsize=936
	palette src=HellbatHellbat14_Pal, size=32, dst=4

HellbatHellbat15: @ Graphic 15
	graphic BPP4, src=HellbatHellbat15_Tiles, size=4576, tile=512, rowsize=1144
	palette src=HellbatHellbat15_Pal, size=32, dst=4

HellbatHellbat16: @ Graphic 16
	graphic BPP4, src=HellbatHellbat16_Tiles, size=4384, tile=512, rowsize=1096
	palette src=HellbatHellbat16_Pal, size=32, dst=4

HellbatHellbat17: @ Graphic 17
	graphic BPP4, src=HellbatHellbat17_Tiles, size=3968, tile=512, rowsize=992
	palette src=HellbatHellbat17_Pal, size=32, dst=4

HellbatHellbat18: @ Graphic 18
	graphic BPP4, src=HellbatHellbat18_Tiles, size=4832, tile=512, rowsize=1208
	palette src=HellbatHellbat18_Pal, size=32, dst=4

HellbatHellbat0_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/0.4bpp"
HellbatHellbat0_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/0.gbapal"

HellbatHellbat1_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/1.4bpp"
HellbatHellbat1_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/1.gbapal"

HellbatHellbat2_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/2.4bpp"
HellbatHellbat2_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/2.gbapal"

HellbatHellbat3_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/3.4bpp"
HellbatHellbat3_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/3.gbapal"

HellbatHellbat4_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/4.4bpp"
HellbatHellbat4_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/4.gbapal"

HellbatHellbat5_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/5.4bpp"
HellbatHellbat5_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/5.gbapal"

HellbatHellbat6_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/6.4bpp"
HellbatHellbat6_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/6.gbapal"

HellbatHellbat7_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/7.4bpp"
HellbatHellbat7_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/7.gbapal"

HellbatHellbat8_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/8.4bpp"
HellbatHellbat8_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/8.gbapal"

HellbatHellbat9_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/9.4bpp"
HellbatHellbat9_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/9.gbapal"

HellbatHellbat10_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/10.4bpp"
HellbatHellbat10_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/10.gbapal"

HellbatHellbat11_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/11.4bpp"
HellbatHellbat11_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/11.gbapal"

HellbatHellbat12_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/12.4bpp"
HellbatHellbat12_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/12.gbapal"

HellbatHellbat13_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/13.4bpp"
HellbatHellbat13_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/13.gbapal"

HellbatHellbat14_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/14.4bpp"
HellbatHellbat14_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/14.gbapal"

HellbatHellbat15_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/15.4bpp"
HellbatHellbat15_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/15.gbapal"

HellbatHellbat16_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/16.4bpp"
HellbatHellbat16_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/16.gbapal"

HellbatHellbat17_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/17.4bpp"
HellbatHellbat17_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/17.gbapal"

HellbatHellbat18_Tiles: .incbin "sprites/chara/hellbat/hellbat/sheet/18.4bpp"
HellbatHellbat18_Pal: .incbin "sprites/chara/hellbat/hellbat/sheet/18.gbapal"
