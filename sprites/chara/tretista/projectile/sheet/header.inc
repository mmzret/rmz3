.balign 4, 0

.global gCharaGraphics_tretista_projectile
gCharaGraphics_tretista_projectile:
TretistaProjectile0: @ Graphic 0
	graphic BPP4, src=TretistaProjectile0_Tiles, size=4608, tile=768, rowsize=1152
	palette src=TretistaProjectile0_Pal, size=32, dst=6

TretistaProjectile0_Tiles: .incbin "sprites/chara/tretista/projectile/sheet/0.4bpp"
TretistaProjectile0_Pal: .incbin "sprites/chara/tretista/projectile/sheet/0.gbapal"
