.balign 4, 0

.global gCharaGraphics_weapon_gale_attack
gCharaGraphics_weapon_gale_attack:
WeaponGaleAttack0: @ Graphic 0
	graphic BPP4, src=WeaponGaleAttack0_Tiles, size=736, tile=48, rowsize=184

WeaponGaleAttack0_Tiles: .incbin "sprites/chara/weapon/gale_attack/sheet/0.4bpp"
