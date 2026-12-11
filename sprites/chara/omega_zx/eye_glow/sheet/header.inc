.balign 4, 0

.global gCharaGraphics_omega_zx_eye_glow
gCharaGraphics_omega_zx_eye_glow:
OmegaZxEyeGlow0: @ Graphic 0
	graphic BPP4, src=OmegaZxEyeGlow0_Tiles, size=736, tile=701, rowsize=184
	palette src=OmegaZxEyeGlow0_Pal, size=32, dst=5

OmegaZxEyeGlow0_Tiles: .incbin "sprites/chara/omega_zx/eye_glow/sheet/0.4bpp"
OmegaZxEyeGlow0_Pal: .incbin "sprites/chara/omega_zx/eye_glow/sheet/0.gbapal"
