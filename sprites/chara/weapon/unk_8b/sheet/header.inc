.balign 4, 0

.global gCharaGraphics_weapon_unk_8b
gCharaGraphics_weapon_unk_8b:
WeaponUnk8b0: @ Graphic 0
	graphic BPP4, src=WeaponUnk8b0_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8b1: @ Graphic 1
	graphic BPP4, src=WeaponUnk8b1_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8b2: @ Graphic 2
	graphic BPP4, src=WeaponUnk8b2_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8b3: @ Graphic 3
	graphic BPP4, src=WeaponUnk8b3_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8b0_Tiles: .incbin "sprites/chara/weapon/unk_8b/sheet/0.4bpp"

WeaponUnk8b1_Tiles: .incbin "sprites/chara/weapon/unk_8b/sheet/1.4bpp"

WeaponUnk8b2_Tiles: .incbin "sprites/chara/weapon/unk_8b/sheet/2.4bpp"

WeaponUnk8b3_Tiles: .incbin "sprites/chara/weapon/unk_8b/sheet/3.4bpp"
