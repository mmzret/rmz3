.balign 4, 0

.global gCharaGraphics_weapon_unk_115
gCharaGraphics_weapon_unk_115:
WeaponUnk1150: @ Graphic 0
	graphic BPP4, src=WeaponUnk1150_Tiles, size=1152, tile=48, rowsize=288

WeaponUnk1151: @ Graphic 1
	graphic BPP4, src=WeaponUnk1151_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1152: @ Graphic 2
	graphic BPP4, src=WeaponUnk1152_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1153: @ Graphic 3
	graphic BPP4, src=WeaponUnk1153_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1154: @ Graphic 4
	graphic BPP4, src=WeaponUnk1154_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1150_Tiles: .incbin "sprites/chara/weapon/unk_115/sheet/0.4bpp"

WeaponUnk1151_Tiles: .incbin "sprites/chara/weapon/unk_115/sheet/1.4bpp"

WeaponUnk1152_Tiles: .incbin "sprites/chara/weapon/unk_115/sheet/2.4bpp"

WeaponUnk1153_Tiles: .incbin "sprites/chara/weapon/unk_115/sheet/3.4bpp"

WeaponUnk1154_Tiles: .incbin "sprites/chara/weapon/unk_115/sheet/4.4bpp"
