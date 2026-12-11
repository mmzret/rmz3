.section .rodata
.balign 4, 0

.global gCharaGraphics_zero_dying
gCharaGraphics_zero_dying:
ZeroDying0: @ Graphic 0
	graphic BPP4, src=ZeroDying0_Tiles, size=1216, tile=0, rowsize=304

ZeroDying1: @ Graphic 1
	graphic BPP4, src=ZeroDying1_Tiles, size=1088, tile=0, rowsize=272

ZeroDying0_Tiles: .incbin "sprites/chara/zero/dying/sheet/0.4bpp"

ZeroDying1_Tiles: .incbin "sprites/chara/zero/dying/sheet/1.4bpp"
