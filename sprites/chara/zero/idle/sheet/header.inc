.section .rodata
.balign 4, 0

.global gCharaGraphics_zero_idle
gCharaGraphics_zero_idle:
ZeroIdle0: @ Graphic 0
	graphic BPP4, src=ZeroIdle0_Tiles, size=896, tile=0, rowsize=224

ZeroIdle1: @ Graphic 1
	graphic BPP4, src=ZeroIdle1_Tiles, size=800, tile=0, rowsize=200

ZeroIdle2: @ Graphic 2
	graphic BPP4, src=ZeroIdle2_Tiles, size=768, tile=0, rowsize=192

ZeroIdle3: @ Graphic 3
	graphic BPP4, src=ZeroIdle3_Tiles, size=800, tile=0, rowsize=200

ZeroIdle0_Tiles: .incbin "sprites/chara/zero/idle/sheet/0.4bpp"

ZeroIdle1_Tiles: .incbin "sprites/chara/zero/idle/sheet/1.4bpp"

ZeroIdle2_Tiles: .incbin "sprites/chara/zero/idle/sheet/2.4bpp"

ZeroIdle3_Tiles: .incbin "sprites/chara/zero/idle/sheet/3.4bpp"
