.balign 4, 0

.global gCharaGraphics_weapon_unk_8a
gCharaGraphics_weapon_unk_8a:
WeaponUnk8a0: @ Graphic 0
	graphic BPP4, src=WeaponUnk8a0_Tiles, size=384, tile=80, rowsize=96

WeaponUnk8a1: @ Graphic 1
	graphic BPP4, src=WeaponUnk8a1_Tiles, size=384, tile=80, rowsize=96

WeaponUnk8a2: @ Graphic 2
	graphic BPP4, src=WeaponUnk8a2_Tiles, size=384, tile=80, rowsize=96

WeaponUnk8a3: @ Graphic 3
	graphic BPP4, src=WeaponUnk8a3_Tiles, size=384, tile=80, rowsize=96

WeaponUnk8a0_Tiles: .incbin "sprites/chara/weapon/unk_8a/sheet/0.4bpp"

WeaponUnk8a1_Tiles: .incbin "sprites/chara/weapon/unk_8a/sheet/1.4bpp"

WeaponUnk8a2_Tiles: .incbin "sprites/chara/weapon/unk_8a/sheet/2.4bpp"

WeaponUnk8a3_Tiles: .incbin "sprites/chara/weapon/unk_8a/sheet/3.4bpp"
