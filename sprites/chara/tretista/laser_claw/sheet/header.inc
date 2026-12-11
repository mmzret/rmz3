.balign 4, 0

.global gCharaGraphics_tretista_laser_claw
gCharaGraphics_tretista_laser_claw:
TretistaLaserClaw0: @ Graphic 0
	graphic BPP4, src=TretistaLaserClaw0_Tiles, size=3456, tile=912, rowsize=864
	palette src=TretistaLaserClaw0_Pal, size=32, dst=7

TretistaLaserClaw0_Tiles: .incbin "sprites/chara/tretista/laser_claw/sheet/0.4bpp"
TretistaLaserClaw0_Pal: .incbin "sprites/chara/tretista/laser_claw/sheet/0.gbapal"
