.balign 4, 0

.global gCharaGraphics_weapon_unk_8c
gCharaGraphics_weapon_unk_8c:
WeaponUnk8c0: @ Graphic 0
	graphic BPP4, src=WeaponUnk8c0_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8c1: @ Graphic 1
	graphic BPP4, src=WeaponUnk8c1_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8c2: @ Graphic 2
	graphic BPP4, src=WeaponUnk8c2_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8c3: @ Graphic 3
	graphic BPP4, src=WeaponUnk8c3_Tiles, size=512, tile=80, rowsize=128

WeaponUnk8c0_Tiles: .incbin "sprites/chara/weapon/unk_8c/sheet/0.4bpp"

WeaponUnk8c1_Tiles: .incbin "sprites/chara/weapon/unk_8c/sheet/1.4bpp"

WeaponUnk8c2_Tiles: .incbin "sprites/chara/weapon/unk_8c/sheet/2.4bpp"

WeaponUnk8c3_Tiles: .incbin "sprites/chara/weapon/unk_8c/sheet/3.4bpp"
