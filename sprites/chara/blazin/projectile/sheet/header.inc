.balign 4, 0

.global gCharaGraphics_blazin_projectile
gCharaGraphics_blazin_projectile:
BlazinProjectile0: @ Graphic 0
	graphic BPP4, src=BlazinProjectile0_Tiles, size=6048, tile=768, rowsize=1512
	palette src=BlazinProjectile0_Pal, size=32, dst=5

BlazinProjectile0_Tiles: .incbin "sprites/chara/blazin/projectile/sheet/0.4bpp"
BlazinProjectile0_Pal: .incbin "sprites/chara/blazin/projectile/sheet/0.gbapal"
