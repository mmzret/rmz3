	animations gCharaAnimations_zero_buster_run
	.4byte .Lzero_buster_run_anim0
	.4byte .Lzero_buster_run_anim1
	.4byte .Lzero_buster_run_anim2

.Lzero_buster_run_anim0:
	ac_frame idx=30, duration=4
	ac_frame idx=0, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=9, duration=4
	ac_frame idx=12, duration=4
	ac_frame idx=15, duration=4
	ac_frame idx=18, duration=4
	ac_frame idx=21, duration=4
	ac_frame idx=24, duration=4
	ac_frame idx=27, duration=4
	ac_goto 1

.Lzero_buster_run_anim1:
	ac_frame idx=31, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=4, duration=4
	ac_frame idx=7, duration=4
	ac_frame idx=10, duration=4
	ac_frame idx=13, duration=4
	ac_frame idx=16, duration=4
	ac_frame idx=19, duration=4
	ac_frame idx=22, duration=4
	ac_frame idx=25, duration=4
	ac_frame idx=28, duration=4
	ac_goto 1

.Lzero_buster_run_anim2:
	ac_frame idx=32, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=8, duration=4
	ac_frame idx=11, duration=4
	ac_frame idx=14, duration=4
	ac_frame idx=17, duration=4
	ac_frame idx=20, duration=4
	ac_frame idx=23, duration=4
	ac_frame idx=26, duration=4
	ac_frame idx=29, duration=4
	ac_goto 1

	.balign 4, 0
