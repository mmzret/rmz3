.balign 4, 0

.global gCharaGraphics_blazin_blazin
gCharaGraphics_blazin_blazin:
BlazinBlazin0: @ Graphic 0
	graphic BPP4, src=BlazinBlazin0_Tiles, size=2848, tile=512, rowsize=712
	palette src=BlazinBlazin0_Pal, size=32, dst=4

BlazinBlazin1: @ Graphic 1
	graphic BPP4, src=BlazinBlazin1_Tiles, size=2816, tile=512, rowsize=704
	palette src=BlazinBlazin1_Pal, size=32, dst=4

BlazinBlazin2: @ Graphic 2
	graphic BPP4, src=BlazinBlazin2_Tiles, size=3520, tile=512, rowsize=880
	palette src=BlazinBlazin2_Pal, size=32, dst=4

BlazinBlazin3: @ Graphic 3
	graphic BPP4, src=BlazinBlazin3_Tiles, size=2336, tile=512, rowsize=584
	palette src=BlazinBlazin3_Pal, size=32, dst=4

BlazinBlazin4: @ Graphic 4
	graphic BPP4, src=BlazinBlazin4_Tiles, size=3040, tile=512, rowsize=760
	palette src=BlazinBlazin4_Pal, size=32, dst=4

BlazinBlazin5: @ Graphic 5
	graphic BPP4, src=BlazinBlazin5_Tiles, size=2688, tile=512, rowsize=672
	palette src=BlazinBlazin5_Pal, size=32, dst=4

BlazinBlazin6: @ Graphic 6
	graphic BPP4, src=BlazinBlazin6_Tiles, size=3584, tile=512, rowsize=896
	palette src=BlazinBlazin6_Pal, size=32, dst=4

BlazinBlazin7: @ Graphic 7
	graphic BPP4, src=BlazinBlazin7_Tiles, size=3040, tile=512, rowsize=760
	palette src=BlazinBlazin7_Pal, size=32, dst=4

BlazinBlazin8: @ Graphic 8
	graphic BPP4, src=BlazinBlazin8_Tiles, size=1536, tile=512, rowsize=384
	palette src=BlazinBlazin8_Pal, size=32, dst=4

BlazinBlazin9: @ Graphic 9
	graphic BPP4, src=BlazinBlazin9_Tiles, size=3008, tile=512, rowsize=752
	palette src=BlazinBlazin9_Pal, size=32, dst=4

BlazinBlazin10: @ Graphic 10
	graphic BPP4, src=BlazinBlazin10_Tiles, size=3392, tile=512, rowsize=848
	palette src=BlazinBlazin10_Pal, size=32, dst=4

BlazinBlazin11: @ Graphic 11
	graphic BPP4, src=BlazinBlazin11_Tiles, size=4064, tile=512, rowsize=1016
	palette src=BlazinBlazin11_Pal, size=32, dst=4

BlazinBlazin12: @ Graphic 12
	graphic BPP4, src=BlazinBlazin12_Tiles, size=2144, tile=512, rowsize=536
	palette src=BlazinBlazin12_Pal, size=32, dst=4

BlazinBlazin0_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/0.4bpp"
BlazinBlazin0_Pal: .incbin "sprites/chara/blazin/blazin/sheet/0.gbapal"

BlazinBlazin1_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/1.4bpp"
BlazinBlazin1_Pal: .incbin "sprites/chara/blazin/blazin/sheet/1.gbapal"

BlazinBlazin2_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/2.4bpp"
BlazinBlazin2_Pal: .incbin "sprites/chara/blazin/blazin/sheet/2.gbapal"

BlazinBlazin3_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/3.4bpp"
BlazinBlazin3_Pal: .incbin "sprites/chara/blazin/blazin/sheet/3.gbapal"

BlazinBlazin4_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/4.4bpp"
BlazinBlazin4_Pal: .incbin "sprites/chara/blazin/blazin/sheet/4.gbapal"

BlazinBlazin5_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/5.4bpp"
BlazinBlazin5_Pal: .incbin "sprites/chara/blazin/blazin/sheet/5.gbapal"

BlazinBlazin6_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/6.4bpp"
BlazinBlazin6_Pal: .incbin "sprites/chara/blazin/blazin/sheet/6.gbapal"

BlazinBlazin7_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/7.4bpp"
BlazinBlazin7_Pal: .incbin "sprites/chara/blazin/blazin/sheet/7.gbapal"

BlazinBlazin8_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/8.4bpp"
BlazinBlazin8_Pal: .incbin "sprites/chara/blazin/blazin/sheet/8.gbapal"

BlazinBlazin9_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/9.4bpp"
BlazinBlazin9_Pal: .incbin "sprites/chara/blazin/blazin/sheet/9.gbapal"

BlazinBlazin10_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/10.4bpp"
BlazinBlazin10_Pal: .incbin "sprites/chara/blazin/blazin/sheet/10.gbapal"

BlazinBlazin11_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/11.4bpp"
BlazinBlazin11_Pal: .incbin "sprites/chara/blazin/blazin/sheet/11.gbapal"

BlazinBlazin12_Tiles: .incbin "sprites/chara/blazin/blazin/sheet/12.4bpp"
BlazinBlazin12_Pal: .incbin "sprites/chara/blazin/blazin/sheet/12.gbapal"
