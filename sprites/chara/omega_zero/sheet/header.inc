.balign 4, 0

.global gCharaGraphics_omega_zero
gCharaGraphics_omega_zero:
OmegaZero0: @ Graphic 0, 0x084054e8
	graphic BPP4, src=OmegaZero0_Tiles, size=992, tile=0, rowsize=248

OmegaZero1: @ Graphic 1, 0x084054f4
	graphic BPP4, src=OmegaZero1_Tiles, size=704, tile=0, rowsize=176

OmegaZero2: @ Graphic 2, 0x08405500
	graphic BPP4, src=OmegaZero2_Tiles, size=704, tile=0, rowsize=176

OmegaZero3: @ Graphic 3, 0x0840550c
	graphic BPP4, src=OmegaZero3_Tiles, size=1184, tile=0, rowsize=296

OmegaZero4: @ Graphic 4
	graphic BPP4, src=OmegaZero4_Tiles, size=576, tile=0, rowsize=144

OmegaZero5: @ Graphic 5
	graphic BPP4, src=OmegaZero5_Tiles, size=1248, tile=0, rowsize=312

OmegaZero6: @ Graphic 6
	graphic BPP4, src=OmegaZero6_Tiles, size=1376, tile=0, rowsize=344

OmegaZero7: @ Graphic 7
	graphic BPP4, src=OmegaZero7_Tiles, size=1248, tile=0, rowsize=312

OmegaZero8: @ Graphic 8
	graphic BPP4, src=OmegaZero8_Tiles, size=608, tile=0, rowsize=152

OmegaZero9: @ Graphic 9
	graphic BPP4, src=OmegaZero9_Tiles, size=1248, tile=0, rowsize=312

OmegaZero0_Tiles: .incbin "sprites/chara/omega_zero/sheet/0.4bpp"

OmegaZero1_Tiles: .incbin "sprites/chara/omega_zero/sheet/1.4bpp"

OmegaZero2_Tiles: .incbin "sprites/chara/omega_zero/sheet/2.4bpp"

OmegaZero3_Tiles: .incbin "sprites/chara/omega_zero/sheet/3.4bpp"

OmegaZero4_Tiles: .incbin "sprites/chara/omega_zero/sheet/4.4bpp"

OmegaZero5_Tiles: .incbin "sprites/chara/omega_zero/sheet/5.4bpp"

OmegaZero6_Tiles: .incbin "sprites/chara/omega_zero/sheet/6.4bpp"

OmegaZero7_Tiles: .incbin "sprites/chara/omega_zero/sheet/7.4bpp"

OmegaZero8_Tiles: .incbin "sprites/chara/omega_zero/sheet/8.4bpp"

OmegaZero9_Tiles: .incbin "sprites/chara/omega_zero/sheet/9.4bpp"
