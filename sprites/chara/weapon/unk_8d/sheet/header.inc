.balign 4, 0

.global gCharaGraphics_weapon_unk_8d
gCharaGraphics_weapon_unk_8d:
WeaponUnk8d0: @ Graphic 0
	graphic BPP4, src=WeaponUnk8d0_Tiles, size=480, tile=80, rowsize=120

WeaponUnk8d0_Tiles: .incbin "sprites/chara/weapon/unk_8d/sheet/0.4bpp"
