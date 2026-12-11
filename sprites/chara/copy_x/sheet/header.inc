.balign 4, 0

.global gCharaGraphics_copy_x
gCharaGraphics_copy_x:
CopyX0: @ Graphic 0
	graphic BPP4, src=CopyX0_Tiles, size=1248, tile=512, rowsize=312
	palette src=CopyX0_Pal, size=32, dst=4

CopyX1: @ Graphic 1
	graphic BPP4, src=CopyX1_Tiles, size=1856, tile=512, rowsize=464
	palette src=CopyX1_Pal, size=32, dst=4

CopyX2: @ Graphic 2
	graphic BPP4, src=CopyX2_Tiles, size=1408, tile=512, rowsize=352
	palette src=CopyX2_Pal, size=32, dst=4

CopyX3: @ Graphic 3
	graphic BPP4, src=CopyX3_Tiles, size=1792, tile=512, rowsize=448
	palette src=CopyX3_Pal, size=32, dst=4

CopyX4: @ Graphic 4
	graphic BPP4, src=CopyX4_Tiles, size=1344, tile=512, rowsize=336
	palette src=CopyX4_Pal, size=32, dst=4

CopyX5: @ Graphic 5
	graphic BPP4, src=CopyX5_Tiles, size=1440, tile=512, rowsize=360
	palette src=CopyX5_Pal, size=32, dst=4

CopyX6: @ Graphic 6
	graphic BPP4, src=CopyX6_Tiles, size=2048, tile=512, rowsize=512
	palette src=CopyX6_Pal, size=32, dst=4

CopyX7: @ Graphic 7
	graphic BPP4, src=CopyX7_Tiles, size=1696, tile=512, rowsize=424
	palette src=CopyX7_Pal, size=32, dst=4

CopyX8: @ Graphic 8
	graphic BPP4, src=CopyX8_Tiles, size=1312, tile=512, rowsize=328
	palette src=CopyX8_Pal, size=32, dst=4

CopyX9: @ Graphic 9
	graphic BPP4, src=CopyX9_Tiles, size=1664, tile=512, rowsize=416
	palette src=CopyX9_Pal, size=32, dst=4

CopyX10: @ Graphic 10
	graphic BPP4, src=CopyX10_Tiles, size=1568, tile=512, rowsize=392
	palette src=CopyX10_Pal, size=32, dst=4

CopyX11: @ Graphic 11
	graphic BPP4, src=CopyX11_Tiles, size=1920, tile=512, rowsize=480
	palette src=CopyX11_Pal, size=32, dst=4

CopyX12: @ Graphic 12
	graphic BPP4, src=CopyX12_Tiles, size=768, tile=512, rowsize=192
	palette src=CopyX12_Pal, size=32, dst=4

CopyX13: @ Graphic 13
	graphic BPP4, src=CopyX13_Tiles, size=1824, tile=512, rowsize=456
	palette src=CopyX13_Pal, size=32, dst=4

CopyX14: @ Graphic 14
	graphic BPP4, src=CopyX14_Tiles, size=1472, tile=512, rowsize=368
	palette src=CopyX14_Pal, size=32, dst=4

CopyX15: @ Graphic 15
	graphic BPP4, src=CopyX15_Tiles, size=1728, tile=512, rowsize=432
	palette src=CopyX15_Pal, size=32, dst=4

CopyX16: @ Graphic 16
	graphic BPP4, src=CopyX16_Tiles, size=1536, tile=512, rowsize=384
	palette src=CopyX16_Pal, size=32, dst=4

CopyX17: @ Graphic 17
	graphic BPP4, src=CopyX17_Tiles, size=1920, tile=512, rowsize=480
	palette src=CopyX17_Pal, size=32, dst=4

CopyX18: @ Graphic 18
	graphic BPP4, src=CopyX18_Tiles, size=1728, tile=512, rowsize=432
	palette src=CopyX18_Pal, size=32, dst=4

CopyX19: @ Graphic 19
	graphic BPP4, src=CopyX19_Tiles, size=1856, tile=512, rowsize=464
	palette src=CopyX19_Pal, size=32, dst=4

CopyX20: @ Graphic 20
	graphic BPP4, src=CopyX20_Tiles, size=1856, tile=512, rowsize=464
	palette src=CopyX20_Pal, size=32, dst=4

CopyX21: @ Graphic 21
	graphic BPP4, src=CopyX21_Tiles, size=1728, tile=512, rowsize=432
	palette src=CopyX21_Pal, size=32, dst=4

CopyX0_Tiles: .incbin "sprites/chara/copy_x/sheet/0.4bpp"
CopyX0_Pal: .incbin "sprites/chara/copy_x/sheet/0.gbapal"

CopyX1_Tiles: .incbin "sprites/chara/copy_x/sheet/1.4bpp"
CopyX1_Pal: .incbin "sprites/chara/copy_x/sheet/1.gbapal"

CopyX2_Tiles: .incbin "sprites/chara/copy_x/sheet/2.4bpp"
CopyX2_Pal: .incbin "sprites/chara/copy_x/sheet/2.gbapal"

CopyX3_Tiles: .incbin "sprites/chara/copy_x/sheet/3.4bpp"
CopyX3_Pal: .incbin "sprites/chara/copy_x/sheet/3.gbapal"

CopyX4_Tiles: .incbin "sprites/chara/copy_x/sheet/4.4bpp"
CopyX4_Pal: .incbin "sprites/chara/copy_x/sheet/4.gbapal"

CopyX5_Tiles: .incbin "sprites/chara/copy_x/sheet/5.4bpp"
CopyX5_Pal: .incbin "sprites/chara/copy_x/sheet/5.gbapal"

CopyX6_Tiles: .incbin "sprites/chara/copy_x/sheet/6.4bpp"
CopyX6_Pal: .incbin "sprites/chara/copy_x/sheet/6.gbapal"

CopyX7_Tiles: .incbin "sprites/chara/copy_x/sheet/7.4bpp"
CopyX7_Pal: .incbin "sprites/chara/copy_x/sheet/7.gbapal"

CopyX8_Tiles: .incbin "sprites/chara/copy_x/sheet/8.4bpp"
CopyX8_Pal: .incbin "sprites/chara/copy_x/sheet/8.gbapal"

CopyX9_Tiles: .incbin "sprites/chara/copy_x/sheet/9.4bpp"
CopyX9_Pal: .incbin "sprites/chara/copy_x/sheet/9.gbapal"

CopyX10_Tiles: .incbin "sprites/chara/copy_x/sheet/10.4bpp"
CopyX10_Pal: .incbin "sprites/chara/copy_x/sheet/10.gbapal"

CopyX11_Tiles: .incbin "sprites/chara/copy_x/sheet/11.4bpp"
CopyX11_Pal: .incbin "sprites/chara/copy_x/sheet/11.gbapal"

CopyX12_Tiles: .incbin "sprites/chara/copy_x/sheet/12.4bpp"
CopyX12_Pal: .incbin "sprites/chara/copy_x/sheet/12.gbapal"

CopyX13_Tiles: .incbin "sprites/chara/copy_x/sheet/13.4bpp"
CopyX13_Pal: .incbin "sprites/chara/copy_x/sheet/13.gbapal"

CopyX14_Tiles: .incbin "sprites/chara/copy_x/sheet/14.4bpp"
CopyX14_Pal: .incbin "sprites/chara/copy_x/sheet/14.gbapal"

CopyX15_Tiles: .incbin "sprites/chara/copy_x/sheet/15.4bpp"
CopyX15_Pal: .incbin "sprites/chara/copy_x/sheet/15.gbapal"

CopyX16_Tiles: .incbin "sprites/chara/copy_x/sheet/16.4bpp"
CopyX16_Pal: .incbin "sprites/chara/copy_x/sheet/16.gbapal"

CopyX17_Tiles: .incbin "sprites/chara/copy_x/sheet/17.4bpp"
CopyX17_Pal: .incbin "sprites/chara/copy_x/sheet/17.gbapal"

CopyX18_Tiles: .incbin "sprites/chara/copy_x/sheet/18.4bpp"
CopyX18_Pal: .incbin "sprites/chara/copy_x/sheet/18.gbapal"

CopyX19_Tiles: .incbin "sprites/chara/copy_x/sheet/19.4bpp"
CopyX19_Pal: .incbin "sprites/chara/copy_x/sheet/19.gbapal"

CopyX20_Tiles: .incbin "sprites/chara/copy_x/sheet/20.4bpp"
CopyX20_Pal: .incbin "sprites/chara/copy_x/sheet/20.gbapal"

CopyX21_Tiles: .incbin "sprites/chara/copy_x/sheet/21.4bpp"
CopyX21_Pal: .incbin "sprites/chara/copy_x/sheet/21.gbapal"
