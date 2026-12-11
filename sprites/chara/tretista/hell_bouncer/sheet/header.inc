.balign 4, 0

.global gCharaGraphics_tretista_hell_bouncer
gCharaGraphics_tretista_hell_bouncer:
TretistaHellBouncer0: @ Graphic 0
	graphic BPP4, src=TretistaHellBouncer0_Tiles, size=8160, tile=768, rowsize=2040
	palette src=TretistaHellBouncer0_Pal, size=32, dst=5

TretistaHellBouncer0_Tiles: .incbin "sprites/chara/tretista/hell_bouncer/sheet/0.4bpp"
TretistaHellBouncer0_Pal: .incbin "sprites/chara/tretista/hell_bouncer/sheet/0.gbapal"
