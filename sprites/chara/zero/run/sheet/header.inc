.section .rodata
.balign 4, 0

.global gCharaGraphics_zero_run
gCharaGraphics_zero_run:
ZeroRun0: @ Graphic 0
	graphic BPP4, src=ZeroRun0_Tiles, size=736, tile=0, rowsize=184

ZeroRun1: @ Graphic 1
	graphic BPP4, src=ZeroRun1_Tiles, size=736, tile=0, rowsize=184

ZeroRun2: @ Graphic 2
	graphic BPP4, src=ZeroRun2_Tiles, size=768, tile=0, rowsize=192

ZeroRun3: @ Graphic 3
	graphic BPP4, src=ZeroRun3_Tiles, size=736, tile=0, rowsize=184

ZeroRun4: @ Graphic 4
	graphic BPP4, src=ZeroRun4_Tiles, size=736, tile=0, rowsize=184

ZeroRun5: @ Graphic 5
	graphic BPP4, src=ZeroRun5_Tiles, size=736, tile=0, rowsize=184

ZeroRun6: @ Graphic 6
	graphic BPP4, src=ZeroRun6_Tiles, size=768, tile=0, rowsize=192

ZeroRun7: @ Graphic 7
	graphic BPP4, src=ZeroRun7_Tiles, size=768, tile=0, rowsize=192

ZeroRun8: @ Graphic 8
	graphic BPP4, src=ZeroRun8_Tiles, size=704, tile=0, rowsize=176

ZeroRun9: @ Graphic 9
	graphic BPP4, src=ZeroRun9_Tiles, size=736, tile=0, rowsize=184

ZeroRun10: @ Graphic 10
	graphic BPP4, src=ZeroRun10_Tiles, size=704, tile=0, rowsize=176

ZeroRun0_Tiles: .incbin "sprites/chara/zero/run/sheet/0.4bpp"

ZeroRun1_Tiles: .incbin "sprites/chara/zero/run/sheet/1.4bpp"

ZeroRun2_Tiles: .incbin "sprites/chara/zero/run/sheet/2.4bpp"

ZeroRun3_Tiles: .incbin "sprites/chara/zero/run/sheet/3.4bpp"

ZeroRun4_Tiles: .incbin "sprites/chara/zero/run/sheet/4.4bpp"

ZeroRun5_Tiles: .incbin "sprites/chara/zero/run/sheet/5.4bpp"

ZeroRun6_Tiles: .incbin "sprites/chara/zero/run/sheet/6.4bpp"

ZeroRun7_Tiles: .incbin "sprites/chara/zero/run/sheet/7.4bpp"

ZeroRun8_Tiles: .incbin "sprites/chara/zero/run/sheet/8.4bpp"

ZeroRun9_Tiles: .incbin "sprites/chara/zero/run/sheet/9.4bpp"

ZeroRun10_Tiles: .incbin "sprites/chara/zero/run/sheet/10.4bpp"
