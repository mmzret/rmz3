.balign 4, 0

.global gCharaGraphics_weapon_lemon
gCharaGraphics_weapon_lemon:
WeaponLemon0: @ Graphic 0
	graphic BPP4, src=WeaponLemon0_Tiles, size=64, tile=48, rowsize=16

WeaponLemon1: @ Graphic 1
	graphic BPP4, src=WeaponLemon1_Tiles, size=64, tile=48, rowsize=16

WeaponLemon2: @ Graphic 2
	graphic BPP4, src=WeaponLemon2_Tiles, size=64, tile=48, rowsize=16

WeaponLemon0_Tiles: .incbin "sprites/chara/weapon/lemon/sheet/0.4bpp"

WeaponLemon1_Tiles: .incbin "sprites/chara/weapon/lemon/sheet/1.4bpp"

WeaponLemon2_Tiles: .incbin "sprites/chara/weapon/lemon/sheet/2.4bpp"
