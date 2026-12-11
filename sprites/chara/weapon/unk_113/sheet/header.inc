.balign 4, 0

.global gCharaGraphics_weapon_unk_113
gCharaGraphics_weapon_unk_113:
WeaponUnk1130: @ Graphic 0
	graphic BPP4, src=WeaponUnk1130_Tiles, size=1152, tile=48, rowsize=288

WeaponUnk1131: @ Graphic 1
	graphic BPP4, src=WeaponUnk1131_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1132: @ Graphic 2
	graphic BPP4, src=WeaponUnk1132_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1133: @ Graphic 3
	graphic BPP4, src=WeaponUnk1133_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1134: @ Graphic 4
	graphic BPP4, src=WeaponUnk1134_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1130_Tiles: .incbin "sprites/chara/weapon/unk_113/sheet/0.4bpp"

WeaponUnk1131_Tiles: .incbin "sprites/chara/weapon/unk_113/sheet/1.4bpp"

WeaponUnk1132_Tiles: .incbin "sprites/chara/weapon/unk_113/sheet/2.4bpp"

WeaponUnk1133_Tiles: .incbin "sprites/chara/weapon/unk_113/sheet/3.4bpp"

WeaponUnk1134_Tiles: .incbin "sprites/chara/weapon/unk_113/sheet/4.4bpp"
