.balign 4, 0

.global gCharaGraphics_omega_zx_exceed_buster
gCharaGraphics_omega_zx_exceed_buster:
OmegaZxExceedBuster0: @ Graphic 0
	graphic BPP4, src=OmegaZxExceedBuster0_Tiles, size=1472, tile=729, rowsize=368
	palette src=OmegaZxExceedBuster0_Pal, size=32, dst=6

OmegaZxExceedBuster0_Tiles: .incbin "sprites/chara/omega_zx/exceed_buster/sheet/0.4bpp"
OmegaZxExceedBuster0_Pal: .incbin "sprites/chara/omega_zx/exceed_buster/sheet/0.gbapal"
