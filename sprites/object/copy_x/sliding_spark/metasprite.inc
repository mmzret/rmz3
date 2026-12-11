	metasprites gObjectMetasprite_copy_x_sliding_spark
	metasprite .Lcopy_x_sliding_spark_0, count=4
	metasprite .Lcopy_x_sliding_spark_1, count=4
	metasprite .Lcopy_x_sliding_spark_2, count=4
	metasprite .Lcopy_x_sliding_spark_3, count=2
	metasprite .Lcopy_x_sliding_spark_4, count=2
	metasprite .Lcopy_x_sliding_spark_5, count=3

.Lcopy_x_sliding_spark_0:
	subsprite SPR_16x16, tile=8, x=-4, y=-16
	subsprite SPR_16x16, YFLIP, tile=8, x=-4, y=0
	subsprite SPR_8x8, tile=33, x=-12, y=-8
	subsprite SPR_8x8, YFLIP, tile=33, x=-12, y=0

.Lcopy_x_sliding_spark_1:
	subsprite SPR_16x16, tile=12, x=-1, y=-16
	subsprite SPR_16x16, YFLIP, tile=12, x=-1, y=0
	subsprite SPR_8x8, tile=31, x=7, y=-24
	subsprite SPR_8x8, YFLIP, tile=31, x=7, y=16

.Lcopy_x_sliding_spark_2:
	subsprite SPR_8x16, tile=24, x=10, y=-24
	subsprite SPR_8x16, YFLIP, tile=24, x=10, y=8
	subsprite SPR_8x8, tile=30, x=10, y=-8
	subsprite SPR_8x8, YFLIP, tile=30, x=10, y=0

.Lcopy_x_sliding_spark_3:
	subsprite SPR_32x16, tile=0, x=-15, y=-13
	subsprite SPR_8x8, tile=32, x=1, y=-21

.Lcopy_x_sliding_spark_4:
	subsprite SPR_16x16, tile=16, x=4, y=-29
	subsprite SPR_16x16, tile=20, x=6, y=-13

.Lcopy_x_sliding_spark_5:
	subsprite SPR_8x16, tile=26, x=20, y=-13
	subsprite SPR_8x8, tile=34, x=12, y=-29
	subsprite SPR_16x8, tile=28, x=12, y=-21
