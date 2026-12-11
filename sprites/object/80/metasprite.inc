	metasprites gObjectMetasprite_80
	metasprite .L80_0, count=4
	metasprite .L80_1, count=4

.L80_0:
	subsprite SPR_32x32, YFLIP, tile=0, x=-32, y=0
	subsprite SPR_32x32, XFLIP|YFLIP, tile=0, x=0, y=0
	subsprite SPR_32x32, XFLIP, tile=0, x=0, y=-32
	subsprite SPR_32x32, tile=0, x=-32, y=-32

.L80_1:
	subsprite SPR_32x32, YFLIP, tile=0, x=-31, y=-1
	subsprite SPR_32x32, XFLIP|YFLIP, tile=0, x=-1, y=-1
	subsprite SPR_32x32, XFLIP, tile=0, x=-1, y=-31
	subsprite SPR_32x32, tile=0, x=-31, y=-31
