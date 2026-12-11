	animations gCharaAnimations_zero_ladder
	.4byte .Lzero_ladder_anim0
	.4byte .Lzero_ladder_anim1
	.4byte .Lzero_ladder_anim2
	.4byte .Lzero_ladder_anim3
	.4byte .Lzero_ladder_anim4
	.4byte .Lzero_ladder_anim5

.Lzero_ladder_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_end

.Lzero_ladder_anim1:
	ac_frame idx=11, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=6, duration=6
	ac_frame idx=10, duration=6
	ac_frame idx=3, duration=6
	ac_frame idx=7, duration=6
	ac_goto 0

.Lzero_ladder_anim2:
	ac_frame idx=14, duration=4
	ac_frame idx=1, duration=4
	ac_end

.Lzero_ladder_anim3:
	ac_frame idx=1, duration=4
	ac_frame idx=14, duration=4
	ac_end

.Lzero_ladder_anim4:
	ac_frame idx=9, duration=6
	ac_frame idx=5, duration=6
	ac_frame idx=12, duration=6
	ac_frame idx=8, duration=6
	ac_frame idx=4, duration=6
	ac_frame idx=13, duration=6
	ac_goto 0

.Lzero_ladder_anim5:
	ac_frame idx=1, duration=4
	ac_frame idx=0, duration=4
	ac_end

	.balign 4, 0
