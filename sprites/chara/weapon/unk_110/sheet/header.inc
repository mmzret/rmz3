.balign 4, 0

.global gCharaGraphics_weapon_unk_110
gCharaGraphics_weapon_unk_110:
WeaponUnk1100: @ Graphic 0
	graphic BPP4, src=WeaponUnk1100_Tiles, size=1152, tile=48, rowsize=288

WeaponUnk1101: @ Graphic 1
	graphic BPP4, src=WeaponUnk1101_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1102: @ Graphic 2
	graphic BPP4, src=WeaponUnk1102_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1103: @ Graphic 3
	graphic BPP4, src=WeaponUnk1103_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1104: @ Graphic 4
	graphic BPP4, src=WeaponUnk1104_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1100_Tiles: .incbin "sprites/chara/weapon/unk_110/sheet/0.4bpp"

WeaponUnk1101_Tiles: .incbin "sprites/chara/weapon/unk_110/sheet/1.4bpp"

WeaponUnk1102_Tiles: .incbin "sprites/chara/weapon/unk_110/sheet/2.4bpp"

WeaponUnk1103_Tiles: .incbin "sprites/chara/weapon/unk_110/sheet/3.4bpp"

WeaponUnk1104_Tiles: .incbin "sprites/chara/weapon/unk_110/sheet/4.4bpp"
