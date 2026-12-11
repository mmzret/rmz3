	animations gCharaAnimations_zero_saber_air_rolling
	.4byte .Lzero_saber_air_rolling_anim0
	.4byte .Lzero_saber_air_rolling_anim1

.Lzero_saber_air_rolling_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=2, duration=1
	ac_frame idx=3, duration=1
	ac_frame idx=4, duration=1
	ac_frame idx=5, duration=1
	ac_frame idx=6, duration=1
	ac_frame idx=7, duration=1
	ac_frame idx=8, duration=1
	ac_frame idx=9, duration=1
	ac_frame idx=10, duration=1
	ac_frame idx=11, duration=2
	ac_frame idx=1, duration=2
	ac_end

.Lzero_saber_air_rolling_anim1:
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=8, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=3, duration=2
	ac_goto 0

	.balign 4, 0
