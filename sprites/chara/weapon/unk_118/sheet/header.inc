.balign 4, 0

.global gCharaGraphics_weapon_unk_118
gCharaGraphics_weapon_unk_118:
WeaponUnk1180: @ Graphic 0
	graphic BPP4, src=WeaponUnk1180_Tiles, size=640, tile=48, rowsize=160

WeaponUnk1181: @ Graphic 1
	graphic BPP4, src=WeaponUnk1181_Tiles, size=640, tile=48, rowsize=160

WeaponUnk1182: @ Graphic 2
	graphic BPP4, src=WeaponUnk1182_Tiles, size=576, tile=48, rowsize=144

WeaponUnk1183: @ Graphic 3
	graphic BPP4, src=WeaponUnk1183_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1180_Tiles: .incbin "sprites/chara/weapon/unk_118/sheet/0.4bpp"

WeaponUnk1181_Tiles: .incbin "sprites/chara/weapon/unk_118/sheet/1.4bpp"

WeaponUnk1182_Tiles: .incbin "sprites/chara/weapon/unk_118/sheet/2.4bpp"

WeaponUnk1183_Tiles: .incbin "sprites/chara/weapon/unk_118/sheet/3.4bpp"
