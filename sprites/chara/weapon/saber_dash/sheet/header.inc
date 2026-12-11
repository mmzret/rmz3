.balign 4, 0

.global gCharaGraphics_weapon_saber_dash
gCharaGraphics_weapon_saber_dash:
WeaponSaberDash0: @ Graphic 0
	graphic BPP4, src=WeaponSaberDash0_Tiles, size=960, tile=48, rowsize=240

WeaponSaberDash1: @ Graphic 1
	graphic BPP4, src=WeaponSaberDash1_Tiles, size=960, tile=48, rowsize=240

WeaponSaberDash2: @ Graphic 2
	graphic BPP4, src=WeaponSaberDash2_Tiles, size=928, tile=48, rowsize=232

WeaponSaberDash0_Tiles: .incbin "sprites/chara/weapon/saber_dash/sheet/0.4bpp"

WeaponSaberDash1_Tiles: .incbin "sprites/chara/weapon/saber_dash/sheet/1.4bpp"

WeaponSaberDash2_Tiles: .incbin "sprites/chara/weapon/saber_dash/sheet/2.4bpp"
