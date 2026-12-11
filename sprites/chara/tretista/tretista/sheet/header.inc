.balign 4, 0

.global gCharaGraphics_tretista_tretista
gCharaGraphics_tretista_tretista:
TretistaTretista0: @ Graphic 0
	graphic BPP4, src=TretistaTretista0_Tiles, size=8160, tile=512, rowsize=2040
	palette src=TretistaTretista0_Pal, size=32, dst=4

TretistaTretista1: @ Graphic 1
	graphic BPP4, src=TretistaTretista1_Tiles, size=5184, tile=512, rowsize=1296
	palette src=TretistaTretista1_Pal, size=32, dst=4

TretistaTretista2: @ Graphic 2
	graphic BPP4, src=TretistaTretista2_Tiles, size=7264, tile=512, rowsize=1816
	palette src=TretistaTretista2_Pal, size=32, dst=4

TretistaTretista3: @ Graphic 3
	graphic BPP4, src=TretistaTretista3_Tiles, size=6944, tile=512, rowsize=1736
	palette src=TretistaTretista3_Pal, size=32, dst=4

TretistaTretista4: @ Graphic 4
	graphic BPP4, src=TretistaTretista4_Tiles, size=7072, tile=512, rowsize=1768
	palette src=TretistaTretista4_Pal, size=32, dst=4

TretistaTretista5: @ Graphic 5
	graphic BPP4, src=TretistaTretista5_Tiles, size=7584, tile=512, rowsize=1896
	palette src=TretistaTretista5_Pal, size=32, dst=4

TretistaTretista6: @ Graphic 6
	graphic BPP4, src=TretistaTretista6_Tiles, size=7680, tile=512, rowsize=1920
	palette src=TretistaTretista6_Pal, size=32, dst=4

TretistaTretista7: @ Graphic 7
	graphic BPP4, src=TretistaTretista7_Tiles, size=7552, tile=512, rowsize=1888
	palette src=TretistaTretista7_Pal, size=32, dst=4

TretistaTretista8: @ Graphic 8
	graphic BPP4, src=TretistaTretista8_Tiles, size=8160, tile=512, rowsize=2040
	palette src=TretistaTretista8_Pal, size=32, dst=4

TretistaTretista0_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/0.4bpp"
TretistaTretista0_Pal: .incbin "sprites/chara/tretista/tretista/sheet/0.gbapal"

TretistaTretista1_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/1.4bpp"
TretistaTretista1_Pal: .incbin "sprites/chara/tretista/tretista/sheet/1.gbapal"

TretistaTretista2_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/2.4bpp"
TretistaTretista2_Pal: .incbin "sprites/chara/tretista/tretista/sheet/2.gbapal"

TretistaTretista3_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/3.4bpp"
TretistaTretista3_Pal: .incbin "sprites/chara/tretista/tretista/sheet/3.gbapal"

TretistaTretista4_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/4.4bpp"
TretistaTretista4_Pal: .incbin "sprites/chara/tretista/tretista/sheet/4.gbapal"

TretistaTretista5_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/5.4bpp"
TretistaTretista5_Pal: .incbin "sprites/chara/tretista/tretista/sheet/5.gbapal"

TretistaTretista6_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/6.4bpp"
TretistaTretista6_Pal: .incbin "sprites/chara/tretista/tretista/sheet/6.gbapal"

TretistaTretista7_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/7.4bpp"
TretistaTretista7_Pal: .incbin "sprites/chara/tretista/tretista/sheet/7.gbapal"

TretistaTretista8_Tiles: .incbin "sprites/chara/tretista/tretista/sheet/8.4bpp"
TretistaTretista8_Pal: .incbin "sprites/chara/tretista/tretista/sheet/8.gbapal"
