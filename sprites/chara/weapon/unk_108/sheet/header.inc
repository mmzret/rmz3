.balign 4, 0

.global gCharaGraphics_weapon_unk_108
gCharaGraphics_weapon_unk_108:
WeaponUnk1080: @ Graphic 0
	graphic BPP4, src=WeaponUnk1080_Tiles, size=1152, tile=48, rowsize=288

WeaponUnk1081: @ Graphic 1
	graphic BPP4, src=WeaponUnk1081_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1082: @ Graphic 2
	graphic BPP4, src=WeaponUnk1082_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1083: @ Graphic 3
	graphic BPP4, src=WeaponUnk1083_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1084: @ Graphic 4
	graphic BPP4, src=WeaponUnk1084_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1080_Tiles: .incbin "sprites/chara/weapon/unk_108/sheet/0.4bpp"

WeaponUnk1081_Tiles: .incbin "sprites/chara/weapon/unk_108/sheet/1.4bpp"

WeaponUnk1082_Tiles: .incbin "sprites/chara/weapon/unk_108/sheet/2.4bpp"

WeaponUnk1083_Tiles: .incbin "sprites/chara/weapon/unk_108/sheet/3.4bpp"

WeaponUnk1084_Tiles: .incbin "sprites/chara/weapon/unk_108/sheet/4.4bpp"
