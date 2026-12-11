.balign 4, 0

.global gCharaGraphics_weapon_unk_116
gCharaGraphics_weapon_unk_116:
WeaponUnk1160: @ Graphic 0
	graphic BPP4, src=WeaponUnk1160_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1161: @ Graphic 1
	graphic BPP4, src=WeaponUnk1161_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1162: @ Graphic 2
	graphic BPP4, src=WeaponUnk1162_Tiles, size=288, tile=48, rowsize=72

WeaponUnk1163: @ Graphic 3
	graphic BPP4, src=WeaponUnk1163_Tiles, size=768, tile=48, rowsize=192

WeaponUnk1164: @ Graphic 4
	graphic BPP4, src=WeaponUnk1164_Tiles, size=928, tile=48, rowsize=232

WeaponUnk1160_Tiles: .incbin "sprites/chara/weapon/unk_116/sheet/0.4bpp"

WeaponUnk1161_Tiles: .incbin "sprites/chara/weapon/unk_116/sheet/1.4bpp"

WeaponUnk1162_Tiles: .incbin "sprites/chara/weapon/unk_116/sheet/2.4bpp"

WeaponUnk1163_Tiles: .incbin "sprites/chara/weapon/unk_116/sheet/3.4bpp"

WeaponUnk1164_Tiles: .incbin "sprites/chara/weapon/unk_116/sheet/4.4bpp"
