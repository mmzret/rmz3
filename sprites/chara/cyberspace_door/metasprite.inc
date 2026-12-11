	metasprites gCharaMetasprite_cyberspace_door
	metasprite .Lcyberspace_door_0, count=4
	metasprite .Lcyberspace_door_1, count=4, sheet=1
	metasprite .Lcyberspace_door_2, count=4, sheet=2

.Lcyberspace_door_0:
	subsprite SPR_8x16, tile=28, x=12, y=-21
	subsprite SPR_8x32, tile=24, x=12, y=-53
	subsprite SPR_32x16, tile=16, x=-20, y=-21
	subsprite SPR_32x32, tile=0, x=-20, y=-53

.Lcyberspace_door_1:
	subsprite SPR_8x16, tile=28, x=12, y=-21
	subsprite SPR_32x16, tile=16, x=-20, y=-21
	subsprite SPR_8x32, tile=24, x=12, y=-53
	subsprite SPR_32x32, tile=0, x=-20, y=-53

.Lcyberspace_door_2:
	subsprite SPR_8x16, XFLIP, tile=28, x=-20, y=-21
	subsprite SPR_32x16, XFLIP, tile=16, x=-12, y=-21
	subsprite SPR_8x32, XFLIP, tile=24, x=-20, y=-53
	subsprite SPR_32x32, XFLIP, tile=0, x=-12, y=-53
