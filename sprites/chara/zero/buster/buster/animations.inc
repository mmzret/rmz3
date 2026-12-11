	animations gCharaAnimations_zero_buster_buster
	.4byte .Lzero_buster_buster_anim0
	.4byte .Lzero_buster_buster_anim1
	.4byte .Lzero_buster_buster_anim2
	.4byte .Lzero_buster_buster_anim3
	.4byte .Lzero_buster_buster_anim4

.Lzero_buster_buster_anim0:
	ac_frame idx=4, duration=2
	ac_frame idx=0, duration=2
	ac_end

.Lzero_buster_buster_anim1:
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=1, duration=4
	ac_end

.Lzero_buster_buster_anim2:
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=4
	ac_end

.Lzero_buster_buster_anim3:
	ac_frame idx=4, duration=2
	ac_frame idx=6, duration=2
	ac_end

.Lzero_buster_buster_anim4:
	ac_frame idx=8, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=7, duration=4
	ac_end

	.balign 4, 0
