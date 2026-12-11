	animations gCharaAnimations_zero_idle
	.4byte .Lzero_idle_anim0

.Lzero_idle_anim0:
	ac_frame idx=4, duration=6
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=0, duration=80
	ac_frame idx=3, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=26
	ac_frame idx=6, duration=4
	ac_goto 0

	.balign 4, 0
