.balign 4, 0

.global gCharaGraphics_weapon_saber_smash
gCharaGraphics_weapon_saber_smash:
WeaponSaberSmash0: @ Graphic 0
	graphic BPP4, src=WeaponSaberSmash0_Tiles, size=1472, tile=48, rowsize=368

WeaponSaberSmash1: @ Graphic 1
	graphic BPP4, src=WeaponSaberSmash1_Tiles, size=1184, tile=48, rowsize=296

WeaponSaberSmash2: @ Graphic 2
	graphic BPP4, src=WeaponSaberSmash2_Tiles, size=704, tile=48, rowsize=176

WeaponSaberSmash3: @ Graphic 3
	graphic BPP4, src=WeaponSaberSmash3_Tiles, size=736, tile=48, rowsize=184

WeaponSaberSmash4: @ Graphic 4
	graphic BPP4, src=WeaponSaberSmash4_Tiles, size=1024, tile=48, rowsize=256

WeaponSaberSmash0_Tiles: .incbin "sprites/chara/weapon/saber_smash/sheet/0.4bpp"

WeaponSaberSmash1_Tiles: .incbin "sprites/chara/weapon/saber_smash/sheet/1.4bpp"

WeaponSaberSmash2_Tiles: .incbin "sprites/chara/weapon/saber_smash/sheet/2.4bpp"

WeaponSaberSmash3_Tiles: .incbin "sprites/chara/weapon/saber_smash/sheet/3.4bpp"

WeaponSaberSmash4_Tiles: .incbin "sprites/chara/weapon/saber_smash/sheet/4.4bpp"
