.balign 4, 0

.global gCharaGraphics_omega_zx_triple_laser
gCharaGraphics_omega_zx_triple_laser:
OmegaZxTripleLaser0: @ Graphic 0
	graphic BPP4, src=OmegaZxTripleLaser0_Tiles, size=1568, tile=729, rowsize=392
	palette src=OmegaZxTripleLaser0_Pal, size=32, dst=8

OmegaZxTripleLaser0_Tiles: .incbin "sprites/chara/omega_zx/triple_laser/sheet/0.4bpp"
OmegaZxTripleLaser0_Pal: .incbin "sprites/chara/omega_zx/triple_laser/sheet/0.gbapal"
