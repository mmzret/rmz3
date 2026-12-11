	metasprites gObjectMetasprite_lever_switch_red
	metasprite .Llever_switch_red_0, count=6
	metasprite .Llever_switch_red_1, count=2
	metasprite .Llever_switch_red_2, count=3
	metasprite .Llever_switch_red_3, count=3
	metasprite .Llever_switch_red_4, count=3
	metasprite .Llever_switch_red_5, count=3

.Llever_switch_red_0:
	subsprite SPR_16x16, XFLIP, tile=0, x=8, y=0
	subsprite SPR_16x16, tile=4, x=-8, y=0
	subsprite SPR_16x16, tile=0, x=-24, y=0
	subsprite SPR_16x16, XFLIP, tile=0, x=8, y=-16
	subsprite SPR_16x16, tile=4, x=-8, y=-16
	subsprite SPR_16x16, tile=0, x=-24, y=-16

.Llever_switch_red_1:
	subsprite SPR_16x16, tile=8, x=-8, y=8
	subsprite SPR_16x8, tile=28, x=-8, y=0

.Llever_switch_red_2:
	subsprite SPR_8x8, tile=33, x=-10, y=16
	subsprite SPR_16x16, tile=12, x=-10, y=6
	subsprite SPR_16x8, tile=28, x=-8, y=0

.Llever_switch_red_3:
	subsprite SPR_8x16, tile=30, x=-15, y=4
	subsprite SPR_16x16, tile=16, x=-9, y=4
	subsprite SPR_16x8, tile=28, x=-8, y=0

.Llever_switch_red_4:
	subsprite SPR_8x8, tile=34, x=1, y=16
	subsprite SPR_16x16, tile=20, x=-6, y=6
	subsprite SPR_16x8, tile=28, x=-8, y=0

.Llever_switch_red_5:
	subsprite SPR_8x8, tile=32, x=7, y=12
	subsprite SPR_16x16, tile=24, x=-5, y=2
	subsprite SPR_16x8, tile=28, x=-8, y=0
