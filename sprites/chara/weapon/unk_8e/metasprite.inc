	metasprites gCharaMetasprite_weapon_unk_8e
	metasprite .Lweapon_unk_8e_0, count=1
	metasprite .Lweapon_unk_8e_1, count=1, sheet=1
	metasprite .Lweapon_unk_8e_2, count=1, sheet=2
	metasprite .Lweapon_unk_8e_3, count=4, sheet=3
	metasprite .Lweapon_unk_8e_4, count=4, sheet=3
	metasprite .Lweapon_unk_8e_5, count=4, sheet=3

.Lweapon_unk_8e_0:
	subsprite SPR_32x32, tile=0, x=-16, y=-16

.Lweapon_unk_8e_1:
	subsprite SPR_32x32, tile=0, x=-16, y=-16

.Lweapon_unk_8e_2:
	subsprite SPR_32x32, tile=0, x=-16, y=-16

.Lweapon_unk_8e_3:
	subsprite SPR_16x16, XFLIP|YFLIP, tile=0, x=0, y=0
	subsprite SPR_16x16, YFLIP, tile=0, x=-16, y=0
	subsprite SPR_16x16, XFLIP, tile=0, x=0, y=-16
	subsprite SPR_16x16, tile=0, x=-16, y=-16

.Lweapon_unk_8e_4:
	subsprite SPR_16x16, YFLIP, tile=4, x=-16, y=0
	subsprite SPR_16x16, XFLIP|YFLIP, tile=4, x=0, y=0
	subsprite SPR_16x16, XFLIP, tile=4, x=0, y=-16
	subsprite SPR_16x16, tile=4, x=-16, y=-16

.Lweapon_unk_8e_5:
	subsprite SPR_16x16, YFLIP, tile=8, x=-16, y=0
	subsprite SPR_16x16, XFLIP|YFLIP, tile=8, x=0, y=0
	subsprite SPR_16x16, XFLIP, tile=8, x=0, y=-16
	subsprite SPR_16x16, tile=8, x=-16, y=-16
