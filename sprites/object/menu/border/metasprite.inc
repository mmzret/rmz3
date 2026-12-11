	metasprites gObjectMetasprite_menu_border
	metasprite .Lmenu_border_0, count=4
	metasprite .Lmenu_border_1, count=4
	metasprite .Lmenu_border_2, count=4

.Lmenu_border_0:
	subsprite SPR_8x8, XFLIP|YFLIP, tile=0, x=11, y=-5
	subsprite SPR_8x8, YFLIP, tile=0, x=-19, y=-5
	subsprite SPR_8x8, XFLIP, tile=0, x=11, y=-45
	subsprite SPR_8x8, tile=0, x=-19, y=-45

.Lmenu_border_1:
	subsprite SPR_8x8, XFLIP|YFLIP, tile=0, x=12, y=-4
	subsprite SPR_8x8, YFLIP, tile=0, x=-20, y=-4
	subsprite SPR_8x8, XFLIP, tile=0, x=12, y=-46
	subsprite SPR_8x8, tile=0, x=-20, y=-46

.Lmenu_border_2:
	subsprite SPR_8x8, XFLIP|YFLIP, tile=0, x=13, y=-3
	subsprite SPR_8x8, YFLIP, tile=0, x=-21, y=-3
	subsprite SPR_8x8, XFLIP, tile=0, x=13, y=-47
	subsprite SPR_8x8, tile=0, x=-21, y=-47
