.balign 4, 0

.global gCharaGraphics_weapon_slash_up
gCharaGraphics_weapon_slash_up:
WeaponSlashUp0: @ Graphic 0
	graphic BPP4, src=WeaponSlashUp0_Tiles, size=1248, tile=48, rowsize=312

WeaponSlashUp1: @ Graphic 1
	graphic BPP4, src=WeaponSlashUp1_Tiles, size=1184, tile=48, rowsize=296

WeaponSlashUp2: @ Graphic 2
	graphic BPP4, src=WeaponSlashUp2_Tiles, size=800, tile=48, rowsize=200

WeaponSlashUp0_Tiles: .incbin "sprites/chara/weapon/slash_up/sheet/0.4bpp"

WeaponSlashUp1_Tiles: .incbin "sprites/chara/weapon/slash_up/sheet/1.4bpp"

WeaponSlashUp2_Tiles: .incbin "sprites/chara/weapon/slash_up/sheet/2.4bpp"
