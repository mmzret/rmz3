.balign 4, 0

.global gCharaGraphics_fefnir
gCharaGraphics_fefnir:
Fefnir0: @ Graphic 0
	graphic BPP4, src=Fefnir0_Tiles, size=1952, tile=0, rowsize=488
	palette src=Fefnir0_Pal, size=32, dst=1

Fefnir1: @ Graphic 1
	graphic BPP4, src=Fefnir1_Tiles, size=960, tile=0, rowsize=240
	palette src=Fefnir1_Pal, size=32, dst=1

Fefnir2: @ Graphic 2
	graphic BPP4, src=Fefnir2_Tiles, size=3680, tile=0, rowsize=920
	palette src=Fefnir2_Pal, size=32, dst=1

Fefnir3: @ Graphic 3
	graphic BPP4, src=Fefnir3_Tiles, size=3968, tile=0, rowsize=992
	palette src=Fefnir3_Pal, size=32, dst=1

Fefnir4: @ Graphic 4
	graphic BPP4, src=Fefnir4_Tiles, size=4032, tile=0, rowsize=1008
	palette src=Fefnir4_Pal, size=32, dst=1

Fefnir5: @ Graphic 5
	graphic BPP4, src=Fefnir5_Tiles, size=2880, tile=0, rowsize=720
	palette src=Fefnir5_Pal, size=32, dst=1

Fefnir6: @ Graphic 6
	graphic BPP4, src=Fefnir6_Tiles, size=2848, tile=0, rowsize=712
	palette src=Fefnir6_Pal, size=32, dst=1

Fefnir7: @ Graphic 7
	graphic BPP4, src=Fefnir7_Tiles, size=3328, tile=0, rowsize=832
	palette src=Fefnir7_Pal, size=32, dst=1

Fefnir8: @ Graphic 8
	graphic BPP4, src=Fefnir8_Tiles, size=2464, tile=0, rowsize=616
	palette src=Fefnir8_Pal, size=32, dst=1

Fefnir9: @ Graphic 9
	graphic BPP4, src=Fefnir9_Tiles, size=4032, tile=0, rowsize=1008
	palette src=Fefnir9_Pal, size=32, dst=1

Fefnir10: @ Graphic 10
	graphic BPP4, src=Fefnir10_Tiles, size=3648, tile=0, rowsize=912
	palette src=Fefnir10_Pal, size=32, dst=1

Fefnir11: @ Graphic 11
	graphic BPP4, src=Fefnir11_Tiles, size=3616, tile=0, rowsize=904
	palette src=Fefnir11_Pal, size=32, dst=1

Fefnir12: @ Graphic 12
	graphic BPP4, src=Fefnir12_Tiles, size=2560, tile=0, rowsize=640
	palette src=Fefnir12_Pal, size=32, dst=1

Fefnir0_Tiles: .incbin "sprites/chara/fefnir/sheet/0.4bpp"
Fefnir0_Pal: .incbin "sprites/chara/fefnir/sheet/0.gbapal"

Fefnir1_Tiles: .incbin "sprites/chara/fefnir/sheet/1.4bpp"
Fefnir1_Pal: .incbin "sprites/chara/fefnir/sheet/1.gbapal"

Fefnir2_Tiles: .incbin "sprites/chara/fefnir/sheet/2.4bpp"
Fefnir2_Pal: .incbin "sprites/chara/fefnir/sheet/2.gbapal"

Fefnir3_Tiles: .incbin "sprites/chara/fefnir/sheet/3.4bpp"
Fefnir3_Pal: .incbin "sprites/chara/fefnir/sheet/3.gbapal"

Fefnir4_Tiles: .incbin "sprites/chara/fefnir/sheet/4.4bpp"
Fefnir4_Pal: .incbin "sprites/chara/fefnir/sheet/4.gbapal"

Fefnir5_Tiles: .incbin "sprites/chara/fefnir/sheet/5.4bpp"
Fefnir5_Pal: .incbin "sprites/chara/fefnir/sheet/5.gbapal"

Fefnir6_Tiles: .incbin "sprites/chara/fefnir/sheet/6.4bpp"
Fefnir6_Pal: .incbin "sprites/chara/fefnir/sheet/6.gbapal"

Fefnir7_Tiles: .incbin "sprites/chara/fefnir/sheet/7.4bpp"
Fefnir7_Pal: .incbin "sprites/chara/fefnir/sheet/7.gbapal"

Fefnir8_Tiles: .incbin "sprites/chara/fefnir/sheet/8.4bpp"
Fefnir8_Pal: .incbin "sprites/chara/fefnir/sheet/8.gbapal"

Fefnir9_Tiles: .incbin "sprites/chara/fefnir/sheet/9.4bpp"
Fefnir9_Pal: .incbin "sprites/chara/fefnir/sheet/9.gbapal"

Fefnir10_Tiles: .incbin "sprites/chara/fefnir/sheet/10.4bpp"
Fefnir10_Pal: .incbin "sprites/chara/fefnir/sheet/10.gbapal"

Fefnir11_Tiles: .incbin "sprites/chara/fefnir/sheet/11.4bpp"
Fefnir11_Pal: .incbin "sprites/chara/fefnir/sheet/11.gbapal"

Fefnir12_Tiles: .incbin "sprites/chara/fefnir/sheet/12.4bpp"
Fefnir12_Pal: .incbin "sprites/chara/fefnir/sheet/12.gbapal"
