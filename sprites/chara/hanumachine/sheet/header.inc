.balign 4, 0

.global gCharaGraphics_hanumachine
gCharaGraphics_hanumachine:
Hanumachine0: @ Graphic 0
	graphic BPP4, src=Hanumachine0_Tiles, size=1376, tile=512, rowsize=344
	palette src=Hanumachine0_Pal, size=32, dst=4

Hanumachine1: @ Graphic 1
	graphic BPP4, src=Hanumachine1_Tiles, size=2656, tile=512, rowsize=664
	palette src=Hanumachine1_Pal, size=32, dst=4

Hanumachine2: @ Graphic 2
	graphic BPP4, src=Hanumachine2_Tiles, size=2720, tile=512, rowsize=680
	palette src=Hanumachine2_Pal, size=32, dst=4

Hanumachine3: @ Graphic 3
	graphic BPP4, src=Hanumachine3_Tiles, size=2080, tile=512, rowsize=520
	palette src=Hanumachine3_Pal, size=32, dst=4

Hanumachine4: @ Graphic 4
	graphic BPP4, src=Hanumachine4_Tiles, size=3072, tile=512, rowsize=768
	palette src=Hanumachine4_Pal, size=32, dst=4

Hanumachine5: @ Graphic 5
	graphic BPP4, src=Hanumachine5_Tiles, size=2880, tile=512, rowsize=720
	palette src=Hanumachine5_Pal, size=32, dst=4

Hanumachine6: @ Graphic 6
	graphic BPP4, src=Hanumachine6_Tiles, size=2784, tile=512, rowsize=696
	palette src=Hanumachine6_Pal, size=32, dst=4

Hanumachine7: @ Graphic 7
	graphic BPP4, src=Hanumachine7_Tiles, size=3360, tile=512, rowsize=840
	palette src=Hanumachine7_Pal, size=32, dst=4

Hanumachine8: @ Graphic 8
	graphic BPP4, src=Hanumachine8_Tiles, size=2816, tile=512, rowsize=704
	palette src=Hanumachine8_Pal, size=32, dst=4

Hanumachine9: @ Graphic 9
	graphic BPP4, src=Hanumachine9_Tiles, size=1632, tile=512, rowsize=408
	palette src=Hanumachine9_Pal, size=32, dst=4

Hanumachine10: @ Graphic 10
	graphic BPP4, src=Hanumachine10_Tiles, size=3168, tile=512, rowsize=792
	palette src=Hanumachine10_Pal, size=32, dst=4

Hanumachine11: @ Graphic 11
	graphic BPP4, src=Hanumachine11_Tiles, size=3968, tile=512, rowsize=992
	palette src=Hanumachine11_Pal, size=32, dst=4

Hanumachine12: @ Graphic 12
	graphic BPP4, src=Hanumachine12_Tiles, size=3840, tile=512, rowsize=960
	palette src=Hanumachine12_Pal, size=32, dst=4

Hanumachine13: @ Graphic 13
	graphic BPP4, src=Hanumachine13_Tiles, size=2720, tile=512, rowsize=680
	palette src=Hanumachine13_Pal, size=32, dst=4

Hanumachine14: @ Graphic 14
	graphic BPP4, src=Hanumachine14_Tiles, size=1792, tile=512, rowsize=448
	palette src=Hanumachine14_Pal, size=32, dst=4

Hanumachine15: @ Graphic 15
	graphic BPP4, src=Hanumachine15_Tiles, size=3200, tile=512, rowsize=800
	palette src=Hanumachine15_Pal, size=32, dst=4

Hanumachine16: @ Graphic 16
	graphic BPP4, src=Hanumachine16_Tiles, size=3616, tile=512, rowsize=904
	palette src=Hanumachine16_Pal, size=32, dst=4

Hanumachine17: @ Graphic 17
	graphic BPP4, src=Hanumachine17_Tiles, size=2720, tile=512, rowsize=680
	palette src=Hanumachine17_Pal, size=32, dst=4

Hanumachine18: @ Graphic 18
	graphic BPP4, src=Hanumachine18_Tiles, size=2656, tile=512, rowsize=664
	palette src=Hanumachine18_Pal, size=32, dst=4

Hanumachine19: @ Graphic 19
	graphic BPP4, src=Hanumachine19_Tiles, size=3008, tile=512, rowsize=752
	palette src=Hanumachine19_Pal, size=32, dst=4

Hanumachine0_Tiles: .incbin "sprites/chara/hanumachine/sheet/0.4bpp"
Hanumachine0_Pal: .incbin "sprites/chara/hanumachine/sheet/0.gbapal"

Hanumachine1_Tiles: .incbin "sprites/chara/hanumachine/sheet/1.4bpp"
Hanumachine1_Pal: .incbin "sprites/chara/hanumachine/sheet/1.gbapal"

Hanumachine2_Tiles: .incbin "sprites/chara/hanumachine/sheet/2.4bpp"
Hanumachine2_Pal: .incbin "sprites/chara/hanumachine/sheet/2.gbapal"

Hanumachine3_Tiles: .incbin "sprites/chara/hanumachine/sheet/3.4bpp"
Hanumachine3_Pal: .incbin "sprites/chara/hanumachine/sheet/3.gbapal"

Hanumachine4_Tiles: .incbin "sprites/chara/hanumachine/sheet/4.4bpp"
Hanumachine4_Pal: .incbin "sprites/chara/hanumachine/sheet/4.gbapal"

Hanumachine5_Tiles: .incbin "sprites/chara/hanumachine/sheet/5.4bpp"
Hanumachine5_Pal: .incbin "sprites/chara/hanumachine/sheet/5.gbapal"

Hanumachine6_Tiles: .incbin "sprites/chara/hanumachine/sheet/6.4bpp"
Hanumachine6_Pal: .incbin "sprites/chara/hanumachine/sheet/6.gbapal"

Hanumachine7_Tiles: .incbin "sprites/chara/hanumachine/sheet/7.4bpp"
Hanumachine7_Pal: .incbin "sprites/chara/hanumachine/sheet/7.gbapal"

Hanumachine8_Tiles: .incbin "sprites/chara/hanumachine/sheet/8.4bpp"
Hanumachine8_Pal: .incbin "sprites/chara/hanumachine/sheet/8.gbapal"

Hanumachine9_Tiles: .incbin "sprites/chara/hanumachine/sheet/9.4bpp"
Hanumachine9_Pal: .incbin "sprites/chara/hanumachine/sheet/9.gbapal"

Hanumachine10_Tiles: .incbin "sprites/chara/hanumachine/sheet/10.4bpp"
Hanumachine10_Pal: .incbin "sprites/chara/hanumachine/sheet/10.gbapal"

Hanumachine11_Tiles: .incbin "sprites/chara/hanumachine/sheet/11.4bpp"
Hanumachine11_Pal: .incbin "sprites/chara/hanumachine/sheet/11.gbapal"

Hanumachine12_Tiles: .incbin "sprites/chara/hanumachine/sheet/12.4bpp"
Hanumachine12_Pal: .incbin "sprites/chara/hanumachine/sheet/12.gbapal"

Hanumachine13_Tiles: .incbin "sprites/chara/hanumachine/sheet/13.4bpp"
Hanumachine13_Pal: .incbin "sprites/chara/hanumachine/sheet/13.gbapal"

Hanumachine14_Tiles: .incbin "sprites/chara/hanumachine/sheet/14.4bpp"
Hanumachine14_Pal: .incbin "sprites/chara/hanumachine/sheet/14.gbapal"

Hanumachine15_Tiles: .incbin "sprites/chara/hanumachine/sheet/15.4bpp"
Hanumachine15_Pal: .incbin "sprites/chara/hanumachine/sheet/15.gbapal"

Hanumachine16_Tiles: .incbin "sprites/chara/hanumachine/sheet/16.4bpp"
Hanumachine16_Pal: .incbin "sprites/chara/hanumachine/sheet/16.gbapal"

Hanumachine17_Tiles: .incbin "sprites/chara/hanumachine/sheet/17.4bpp"
Hanumachine17_Pal: .incbin "sprites/chara/hanumachine/sheet/17.gbapal"

Hanumachine18_Tiles: .incbin "sprites/chara/hanumachine/sheet/18.4bpp"
Hanumachine18_Pal: .incbin "sprites/chara/hanumachine/sheet/18.gbapal"

Hanumachine19_Tiles: .incbin "sprites/chara/hanumachine/sheet/19.4bpp"
Hanumachine19_Pal: .incbin "sprites/chara/hanumachine/sheet/19.gbapal"
