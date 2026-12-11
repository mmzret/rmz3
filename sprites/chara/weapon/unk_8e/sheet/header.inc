.balign 4, 0

.global gCharaGraphics_weapon_unk_8e
gCharaGraphics_weapon_unk_8e:
WeaponUnk8e0: @ Graphic 0
	graphic BPP4, src=WeaponUnk8e0_Tiles, size=512, tile=48, rowsize=128

WeaponUnk8e1: @ Graphic 1
	graphic BPP4, src=WeaponUnk8e1_Tiles, size=512, tile=48, rowsize=128

WeaponUnk8e2: @ Graphic 2
	graphic BPP4, src=WeaponUnk8e2_Tiles, size=512, tile=48, rowsize=128

WeaponUnk8e3: @ Graphic 3
	graphic BPP4, src=WeaponUnk8e3_Tiles, size=384, tile=48, rowsize=96

WeaponUnk8e0_Tiles: .incbin "sprites/chara/weapon/unk_8e/sheet/0.4bpp"

WeaponUnk8e1_Tiles: .incbin "sprites/chara/weapon/unk_8e/sheet/1.4bpp"

WeaponUnk8e2_Tiles: .incbin "sprites/chara/weapon/unk_8e/sheet/2.4bpp"

WeaponUnk8e3_Tiles: .incbin "sprites/chara/weapon/unk_8e/sheet/3.4bpp"
