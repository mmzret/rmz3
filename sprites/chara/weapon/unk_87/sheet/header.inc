.balign 4, 0

.global gCharaGraphics_weapon_unk_87
gCharaGraphics_weapon_unk_87:
WeaponUnk870: @ Graphic 0
	graphic BPP4, src=WeaponUnk870_Tiles, size=192, tile=59, rowsize=48

WeaponUnk871: @ Graphic 1
	graphic BPP4, src=WeaponUnk871_Tiles, size=192, tile=59, rowsize=48

WeaponUnk872: @ Graphic 2
	graphic BPP4, src=WeaponUnk872_Tiles, size=192, tile=59, rowsize=48

WeaponUnk873: @ Graphic 3
	graphic BPP4, src=WeaponUnk873_Tiles, size=192, tile=59, rowsize=48

WeaponUnk870_Tiles: .incbin "sprites/chara/weapon/unk_87/sheet/0.4bpp"

WeaponUnk871_Tiles: .incbin "sprites/chara/weapon/unk_87/sheet/1.4bpp"

WeaponUnk872_Tiles: .incbin "sprites/chara/weapon/unk_87/sheet/2.4bpp"

WeaponUnk873_Tiles: .incbin "sprites/chara/weapon/unk_87/sheet/3.4bpp"
