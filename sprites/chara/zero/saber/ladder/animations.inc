	animations gCharaAnimations_zero_saber_ladder
	.4byte .Lzero_saber_ladder_anim0
	.4byte .Lzero_saber_ladder_anim1

.Lzero_saber_ladder_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=1
	ac_frame idx=2, duration=1
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=6
	ac_end

.Lzero_saber_ladder_anim1:
	ac_frame idx=0, duration=2
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=2
	ac_frame idx=8, duration=2
	ac_end

	.balign 4, 0
