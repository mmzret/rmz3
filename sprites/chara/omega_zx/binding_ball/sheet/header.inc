.balign 4, 0

.global gCharaGraphics_omega_zx_binding_ball
gCharaGraphics_omega_zx_binding_ball:
OmegaZxBindingBall0: @ Graphic 0
	graphic BPP4, src=OmegaZxBindingBall0_Tiles, size=3008, tile=729, rowsize=752
	palette src=OmegaZxBindingBall0_Pal, size=32, dst=6

OmegaZxBindingBall0_Tiles: .incbin "sprites/chara/omega_zx/binding_ball/sheet/0.4bpp"
OmegaZxBindingBall0_Pal: .incbin "sprites/chara/omega_zx/binding_ball/sheet/0.gbapal"
