.balign 4, 0

.global gCharaGraphics_weapon_throw_blade
gCharaGraphics_weapon_throw_blade:
WeaponThrowBlade0: @ Graphic 0
	graphic BPP4, src=WeaponThrowBlade0_Tiles, size=736, tile=48, rowsize=184

WeaponThrowBlade1: @ Graphic 1
	graphic BPP4, src=WeaponThrowBlade1_Tiles, size=1536, tile=48, rowsize=384

WeaponThrowBlade0_Tiles: .incbin "sprites/chara/weapon/throw_blade/sheet/0.4bpp"

WeaponThrowBlade1_Tiles: .incbin "sprites/chara/weapon/throw_blade/sheet/1.4bpp"
