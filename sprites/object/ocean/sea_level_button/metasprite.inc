	metasprites gObjectMetasprite_ocean_sea_level_button
	metasprite .Locean_sea_level_button_0, count=2
	metasprite .Locean_sea_level_button_1, count=2
	metasprite .Locean_sea_level_button_2, count=4

.Locean_sea_level_button_0:
	subsprite SPR_16x16, XFLIP, tile=0, x=0, y=-12
	subsprite SPR_16x16, tile=0, x=-16, y=-12

.Locean_sea_level_button_1:
	subsprite SPR_16x16, XFLIP, tile=4, x=0, y=-12
	subsprite SPR_16x16, tile=4, x=-16, y=-12

.Locean_sea_level_button_2:
	subsprite SPR_16x8, tile=8, x=-8, y=-4
	subsprite SPR_16x8, tile=10, x=-4, y=-12
	subsprite SPR_16x16, XFLIP, tile=4, x=0, y=-12
	subsprite SPR_16x16, tile=4, x=-16, y=-12
