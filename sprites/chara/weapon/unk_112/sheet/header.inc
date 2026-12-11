.balign 4, 0

.global gCharaGraphics_weapon_unk_112
gCharaGraphics_weapon_unk_112:
WeaponUnk1120: @ Graphic 0
	graphic BPP4, src=WeaponUnk1120_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1121: @ Graphic 1
	graphic BPP4, src=WeaponUnk1121_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1122: @ Graphic 2
	graphic BPP4, src=WeaponUnk1122_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1123: @ Graphic 3
	graphic BPP4, src=WeaponUnk1123_Tiles, size=768, tile=48, rowsize=192

WeaponUnk1124: @ Graphic 4
	graphic BPP4, src=WeaponUnk1124_Tiles, size=928, tile=48, rowsize=232

WeaponUnk1120_Tiles: .incbin "sprites/chara/weapon/unk_112/sheet/0.4bpp"

WeaponUnk1121_Tiles: .incbin "sprites/chara/weapon/unk_112/sheet/1.4bpp"

WeaponUnk1122_Tiles: .incbin "sprites/chara/weapon/unk_112/sheet/2.4bpp"

WeaponUnk1123_Tiles: .incbin "sprites/chara/weapon/unk_112/sheet/3.4bpp"

WeaponUnk1124_Tiles: .incbin "sprites/chara/weapon/unk_112/sheet/4.4bpp"
