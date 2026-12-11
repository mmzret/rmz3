.balign 4, 0

.global gCharaGraphics_weapon_blizz_arrow
gCharaGraphics_weapon_blizz_arrow:
WeaponBlizzArrow0: @ Graphic 0
	graphic BPP4, src=WeaponBlizzArrow0_Tiles, size=800, tile=65, rowsize=200

WeaponBlizzArrow0_Tiles: .incbin "sprites/chara/weapon/blizz_arrow/sheet/0.4bpp"
