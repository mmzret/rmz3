	metasprites gObjectMetasprite_resistance_base_elevator_mmx
	metasprite .Lresistance_base_elevator_mmx_0, count=10
	metasprite .Lresistance_base_elevator_mmx_1, count=2

.Lresistance_base_elevator_mmx_0:
	subsprite SPR_32x8, tile=36, x=-32, y=13
	subsprite SPR_32x16, tile=16, x=-32, y=-3
	subsprite SPR_32x8, tile=32, x=-24, y=-70
	subsprite SPR_32x8, XFLIP, tile=36, x=0, y=13
	subsprite SPR_32x16, XFLIP, tile=16, x=0, y=-3
	subsprite SPR_32x8, XFLIP, tile=32, x=-8, y=-70
	subsprite SPR_8x8, XFLIP, tile=40, x=24, y=-65
	subsprite SPR_32x32, XFLIP, tile=0, x=0, y=-97
	subsprite SPR_8x8, tile=40, x=-32, y=-65
	subsprite SPR_32x32, tile=0, x=-32, y=-97

.Lresistance_base_elevator_mmx_1:
	subsprite SPR_32x16, XFLIP, tile=24, x=0, y=-9
	subsprite SPR_32x16, tile=24, x=-32, y=-9
