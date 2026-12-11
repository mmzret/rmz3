.balign 4, 0

.global gCharaGraphics_zero_walk
gCharaGraphics_zero_walk:
ZeroWalk0: @ Graphic 0
	graphic BPP4|NO_PAL, src=ZeroWalk0_Tiles, size=960, tile=0, rowsize=240
	palette src=ZeroWalk0_Pal, size=0, dst=0

ZeroWalk1: @ Graphic 1
	graphic BPP4|NO_PAL, src=ZeroWalk1_Tiles, size=832, tile=0, rowsize=208
	palette src=ZeroWalk1_Pal, size=0, dst=0

ZeroWalk2: @ Graphic 2
	graphic BPP4|NO_PAL, src=ZeroWalk2_Tiles, size=800, tile=0, rowsize=200
	palette src=ZeroWalk2_Pal, size=0, dst=0

ZeroWalk3: @ Graphic 3
	graphic BPP4|NO_PAL, src=ZeroWalk3_Tiles, size=896, tile=0, rowsize=224
	palette src=ZeroWalk3_Pal, size=0, dst=0

ZeroWalk4: @ Graphic 4
	graphic BPP4|NO_PAL, src=ZeroWalk4_Tiles, size=800, tile=0, rowsize=200
	palette src=ZeroWalk4_Pal, size=0, dst=0

ZeroWalk5: @ Graphic 5
	graphic BPP4|NO_PAL, src=ZeroWalk5_Tiles, size=832, tile=0, rowsize=208
	palette src=ZeroWalk5_Pal, size=0, dst=0

ZeroWalk0_Tiles: .incbin "sprites/chara/zero/walk/sheet/0.4bpp"
ZeroWalk0_Pal:

ZeroWalk1_Tiles: .incbin "sprites/chara/zero/walk/sheet/1.4bpp"
ZeroWalk1_Pal:

ZeroWalk2_Tiles: .incbin "sprites/chara/zero/walk/sheet/2.4bpp"
ZeroWalk2_Pal:

ZeroWalk3_Tiles: .incbin "sprites/chara/zero/walk/sheet/3.4bpp"
ZeroWalk3_Pal:

ZeroWalk4_Tiles: .incbin "sprites/chara/zero/walk/sheet/4.4bpp"
ZeroWalk4_Pal:

ZeroWalk5_Tiles: .incbin "sprites/chara/zero/walk/sheet/5.4bpp"
ZeroWalk5_Pal:
