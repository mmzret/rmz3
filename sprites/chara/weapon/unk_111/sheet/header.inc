.balign 4, 0

.global gCharaGraphics_weapon_unk_111
gCharaGraphics_weapon_unk_111:
WeaponUnk1110: @ Graphic 0
	graphic BPP4, src=WeaponUnk1110_Tiles, size=1152, tile=48, rowsize=288

WeaponUnk1111: @ Graphic 1
	graphic BPP4, src=WeaponUnk1111_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1112: @ Graphic 2
	graphic BPP4, src=WeaponUnk1112_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1113: @ Graphic 3
	graphic BPP4, src=WeaponUnk1113_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1114: @ Graphic 4
	graphic BPP4, src=WeaponUnk1114_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1110_Tiles: .incbin "sprites/chara/weapon/unk_111/sheet/0.4bpp"

WeaponUnk1111_Tiles: .incbin "sprites/chara/weapon/unk_111/sheet/1.4bpp"

WeaponUnk1112_Tiles: .incbin "sprites/chara/weapon/unk_111/sheet/2.4bpp"

WeaponUnk1113_Tiles: .incbin "sprites/chara/weapon/unk_111/sheet/3.4bpp"

WeaponUnk1114_Tiles: .incbin "sprites/chara/weapon/unk_111/sheet/4.4bpp"
