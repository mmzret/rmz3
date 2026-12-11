	animations gCharaAnimations_zero_buster_wall
	.4byte .Lzero_buster_wall_anim0
	.4byte .Lzero_buster_wall_anim1
	.4byte .Lzero_buster_wall_anim2

.Lzero_buster_wall_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_end

.Lzero_buster_wall_anim1:
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_goto 2

.Lzero_buster_wall_anim2:
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=4
	ac_end

	.balign 4, 0
