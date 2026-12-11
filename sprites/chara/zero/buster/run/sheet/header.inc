.balign 4, 0

.global gCharaGraphics_zero_buster_run
gCharaGraphics_zero_buster_run:
ZeroBusterRun0: @ Graphic 0
	graphic BPP4, src=ZeroBusterRun0_Tiles, size=1120, tile=0, rowsize=280

ZeroBusterRun1: @ Graphic 1
	graphic BPP4, src=ZeroBusterRun1_Tiles, size=1120, tile=0, rowsize=280

ZeroBusterRun2: @ Graphic 2
	graphic BPP4, src=ZeroBusterRun2_Tiles, size=1184, tile=0, rowsize=296

ZeroBusterRun3: @ Graphic 3
	graphic BPP4, src=ZeroBusterRun3_Tiles, size=1152, tile=0, rowsize=288

ZeroBusterRun4: @ Graphic 4
	graphic BPP4, src=ZeroBusterRun4_Tiles, size=1120, tile=0, rowsize=280

ZeroBusterRun5: @ Graphic 5
	graphic BPP4, src=ZeroBusterRun5_Tiles, size=1184, tile=0, rowsize=296

ZeroBusterRun6: @ Graphic 6
	graphic BPP4, src=ZeroBusterRun6_Tiles, size=1152, tile=0, rowsize=288

ZeroBusterRun7: @ Graphic 7
	graphic BPP4, src=ZeroBusterRun7_Tiles, size=1216, tile=0, rowsize=304

ZeroBusterRun8: @ Graphic 8
	graphic BPP4, src=ZeroBusterRun8_Tiles, size=1184, tile=0, rowsize=296

ZeroBusterRun9: @ Graphic 9
	graphic BPP4, src=ZeroBusterRun9_Tiles, size=1088, tile=0, rowsize=272

ZeroBusterRun10: @ Graphic 10
	graphic BPP4, src=ZeroBusterRun10_Tiles, size=1152, tile=0, rowsize=288

ZeroBusterRun0_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/0.4bpp"

ZeroBusterRun1_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/1.4bpp"

ZeroBusterRun2_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/2.4bpp"

ZeroBusterRun3_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/3.4bpp"

ZeroBusterRun4_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/4.4bpp"

ZeroBusterRun5_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/5.4bpp"

ZeroBusterRun6_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/6.4bpp"

ZeroBusterRun7_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/7.4bpp"

ZeroBusterRun8_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/8.4bpp"

ZeroBusterRun9_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/9.4bpp"

ZeroBusterRun10_Tiles: .incbin "sprites/chara/zero/buster/run/sheet/10.4bpp"
