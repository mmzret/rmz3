.balign 4, 0

.global gCharaGraphics_weapon_semi_buster
gCharaGraphics_weapon_semi_buster:
WeaponSemiBuster0: @ Graphic 0
	graphic BPP4, src=WeaponSemiBuster0_Tiles, size=576, tile=65, rowsize=144

WeaponSemiBuster0_Tiles: .incbin "sprites/chara/weapon/semi_buster/sheet/0.4bpp"
