.balign 4, 0

.global gCharaGraphics_anubis
gCharaGraphics_anubis:
Anubis0: @ Graphic 0
	graphic BPP4, src=Anubis0_Tiles, size=3648, tile=512, rowsize=912
	palette src=Anubis0_Pal, size=32, dst=4

Anubis1: @ Graphic 1
	graphic BPP4, src=Anubis1_Tiles, size=3264, tile=512, rowsize=816
	palette src=Anubis1_Pal, size=32, dst=4

Anubis2: @ Graphic 2
	graphic BPP4, src=Anubis2_Tiles, size=4000, tile=512, rowsize=1000
	palette src=Anubis2_Pal, size=32, dst=4

Anubis3: @ Graphic 3
	graphic BPP4, src=Anubis3_Tiles, size=2976, tile=512, rowsize=744
	palette src=Anubis3_Pal, size=32, dst=4

Anubis4: @ Graphic 4
	graphic BPP4, src=Anubis4_Tiles, size=3968, tile=512, rowsize=992
	palette src=Anubis4_Pal, size=32, dst=4

Anubis0_Tiles: .incbin "sprites/chara/anubis/sheet/0.4bpp"
Anubis0_Pal: .incbin "sprites/chara/anubis/sheet/0.gbapal"

Anubis1_Tiles: .incbin "sprites/chara/anubis/sheet/1.4bpp"
Anubis1_Pal: .incbin "sprites/chara/anubis/sheet/1.gbapal"

Anubis2_Tiles: .incbin "sprites/chara/anubis/sheet/2.4bpp"
Anubis2_Pal: .incbin "sprites/chara/anubis/sheet/2.gbapal"

Anubis3_Tiles: .incbin "sprites/chara/anubis/sheet/3.4bpp"
Anubis3_Pal: .incbin "sprites/chara/anubis/sheet/3.gbapal"

Anubis4_Tiles: .incbin "sprites/chara/anubis/sheet/4.4bpp"
Anubis4_Pal: .incbin "sprites/chara/anubis/sheet/4.gbapal"
