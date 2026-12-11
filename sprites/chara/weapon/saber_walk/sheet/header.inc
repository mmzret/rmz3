.balign 4, 0

.global gCharaGraphics_weapon_saber_walk
gCharaGraphics_weapon_saber_walk:
WeaponSaberWalk0: @ Graphic 0
	graphic BPP4, src=WeaponSaberWalk0_Tiles, size=896, tile=48, rowsize=224

WeaponSaberWalk1: @ Graphic 1
	graphic BPP4, src=WeaponSaberWalk1_Tiles, size=896, tile=48, rowsize=224

WeaponSaberWalk2: @ Graphic 2
	graphic BPP4, src=WeaponSaberWalk2_Tiles, size=704, tile=48, rowsize=176

WeaponSaberWalk3: @ Graphic 3
	graphic BPP4, src=WeaponSaberWalk3_Tiles, size=192, tile=48, rowsize=48

WeaponSaberWalk4: @ Graphic 4
	graphic BPP4, src=WeaponSaberWalk4_Tiles, size=192, tile=48, rowsize=48

WeaponSaberWalk5: @ Graphic 5
	graphic BPP4, src=WeaponSaberWalk5_Tiles, size=192, tile=48, rowsize=48

WeaponSaberWalk6: @ Graphic 6
	graphic BPP4, src=WeaponSaberWalk6_Tiles, size=64, tile=48, rowsize=16

WeaponSaberWalk0_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/0.4bpp"

WeaponSaberWalk1_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/1.4bpp"

WeaponSaberWalk2_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/2.4bpp"

WeaponSaberWalk3_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/3.4bpp"

WeaponSaberWalk4_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/4.4bpp"

WeaponSaberWalk5_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/5.4bpp"

WeaponSaberWalk6_Tiles: .incbin "sprites/chara/weapon/saber_walk/sheet/6.4bpp"
