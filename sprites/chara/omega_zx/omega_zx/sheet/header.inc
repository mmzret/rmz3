.balign 4, 0

.global gCharaGraphics_omega_zx_omega_zx
gCharaGraphics_omega_zx_omega_zx:
OmegaZxOmegaZx0: @ Graphic 0
	graphic BPP4, src=OmegaZxOmegaZx0_Tiles, size=6048, tile=512, rowsize=1512
	palette src=OmegaZxOmegaZx0_Pal, size=32, dst=4

OmegaZxOmegaZx0_Tiles: .incbin "sprites/chara/omega_zx/omega_zx/sheet/0.4bpp"
OmegaZxOmegaZx0_Pal: .incbin "sprites/chara/omega_zx/omega_zx/sheet/0.gbapal"
