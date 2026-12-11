	animations gCharaAnimations_zero_air
	.4byte .Lzero_air_anim0
	.4byte .Lzero_air_anim1
	.4byte .Lzero_air_anim2
	.4byte .Lzero_air_anim3
	.4byte .Lzero_air_anim4

.Lzero_air_anim0:
	ac_frame idx=14, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_goto 2

.Lzero_air_anim1:
	ac_frame idx=6, duration=4
	ac_frame idx=8, duration=3
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=3
	ac_frame idx=11, duration=3
	ac_goto 2

.Lzero_air_anim2:
	ac_frame idx=12, duration=3
	ac_frame idx=13, duration=4
	ac_end

.Lzero_air_anim3:
	ac_frame idx=0, duration=4
	ac_frame idx=15, duration=4
	ac_frame idx=16, duration=3
	ac_frame idx=17, duration=3
	ac_frame idx=18, duration=3
	ac_frame idx=19, duration=3
	ac_goto 2

.Lzero_air_anim4:
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=3
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=3
	ac_frame idx=11, duration=3
	ac_goto 2

	.balign 4, 0
