.balign 4, 0

.global gCharaGraphics_childre
gCharaGraphics_childre:
Childre0: @ Graphic 0
	graphic BPP4, src=Childre0_Tiles, size=3744, tile=512, rowsize=936
	palette src=Childre0_Pal, size=32, dst=4

Childre1: @ Graphic 1
	graphic BPP4, src=Childre1_Tiles, size=2400, tile=512, rowsize=600
	palette src=Childre1_Pal, size=32, dst=4

Childre2: @ Graphic 2
	graphic BPP4, src=Childre2_Tiles, size=3648, tile=512, rowsize=912
	palette src=Childre2_Pal, size=32, dst=4

Childre3: @ Graphic 3
	graphic BPP4, src=Childre3_Tiles, size=3584, tile=512, rowsize=896
	palette src=Childre3_Pal, size=32, dst=4

Childre4: @ Graphic 4
	graphic BPP4, src=Childre4_Tiles, size=4000, tile=512, rowsize=1000
	palette src=Childre4_Pal, size=32, dst=4

Childre5: @ Graphic 5
	graphic BPP4, src=Childre5_Tiles, size=3648, tile=512, rowsize=912
	palette src=Childre5_Pal, size=32, dst=4

Childre6: @ Graphic 6
	graphic BPP4, src=Childre6_Tiles, size=3872, tile=512, rowsize=968
	palette src=Childre6_Pal, size=32, dst=4

Childre7: @ Graphic 7
	graphic BPP4, src=Childre7_Tiles, size=3968, tile=512, rowsize=992
	palette src=Childre7_Pal, size=32, dst=4

Childre0_Tiles: .incbin "sprites/chara/childre/sheet/0.4bpp"
Childre0_Pal: .incbin "sprites/chara/childre/sheet/0.gbapal"

Childre1_Tiles: .incbin "sprites/chara/childre/sheet/1.4bpp"
Childre1_Pal: .incbin "sprites/chara/childre/sheet/1.gbapal"

Childre2_Tiles: .incbin "sprites/chara/childre/sheet/2.4bpp"
Childre2_Pal: .incbin "sprites/chara/childre/sheet/2.gbapal"

Childre3_Tiles: .incbin "sprites/chara/childre/sheet/3.4bpp"
Childre3_Pal: .incbin "sprites/chara/childre/sheet/3.gbapal"

Childre4_Tiles: .incbin "sprites/chara/childre/sheet/4.4bpp"
Childre4_Pal: .incbin "sprites/chara/childre/sheet/4.gbapal"

Childre5_Tiles: .incbin "sprites/chara/childre/sheet/5.4bpp"
Childre5_Pal: .incbin "sprites/chara/childre/sheet/5.gbapal"

Childre6_Tiles: .incbin "sprites/chara/childre/sheet/6.4bpp"
Childre6_Pal: .incbin "sprites/chara/childre/sheet/6.gbapal"

Childre7_Tiles: .incbin "sprites/chara/childre/sheet/7.4bpp"
Childre7_Pal: .incbin "sprites/chara/childre/sheet/7.gbapal"
