.balign 4, 0

.global gCharaGraphics_weapon_unk_119
gCharaGraphics_weapon_unk_119:
WeaponUnk1190: @ Graphic 0
	graphic BPP4, src=WeaponUnk1190_Tiles, size=640, tile=48, rowsize=160

WeaponUnk1191: @ Graphic 1
	graphic BPP4, src=WeaponUnk1191_Tiles, size=640, tile=48, rowsize=160

WeaponUnk1192: @ Graphic 2
	graphic BPP4, src=WeaponUnk1192_Tiles, size=576, tile=48, rowsize=144

WeaponUnk1193: @ Graphic 3
	graphic BPP4, src=WeaponUnk1193_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1190_Tiles: .incbin "sprites/chara/weapon/unk_119/sheet/0.4bpp"

WeaponUnk1191_Tiles: .incbin "sprites/chara/weapon/unk_119/sheet/1.4bpp"

WeaponUnk1192_Tiles: .incbin "sprites/chara/weapon/unk_119/sheet/2.4bpp"

WeaponUnk1193_Tiles: .incbin "sprites/chara/weapon/unk_119/sheet/3.4bpp"
