	animations gCharaAnimations_zero_teleport_start
	.4byte .Lzero_teleport_start_anim0
	.4byte .Lzero_teleport_start_anim1
	.4byte .Lzero_teleport_start_anim2

.Lzero_teleport_start_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=2, duration=1
	ac_frame idx=4, duration=4
	ac_frame idx=1, duration=4
	ac_goto 1

.Lzero_teleport_start_anim1:
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=6
	ac_frame idx=8, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=11, duration=2
	ac_frame idx=12, duration=2
	ac_frame idx=13, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=16, duration=2
	ac_frame idx=17, duration=2
	ac_end

.Lzero_teleport_start_anim2:
	ac_frame idx=33, duration=2
	ac_frame idx=32, duration=2
	ac_frame idx=31, duration=2
	ac_frame idx=30, duration=2
	ac_frame idx=29, duration=2
	ac_frame idx=28, duration=2
	ac_frame idx=27, duration=2
	ac_frame idx=26, duration=2
	ac_frame idx=25, duration=2
	ac_frame idx=24, duration=2
	ac_frame idx=23, duration=2
	ac_frame idx=22, duration=2
	ac_frame idx=21, duration=2
	ac_frame idx=20, duration=2
	ac_frame idx=19, duration=2
	ac_frame idx=18, duration=2
	ac_frame idx=7, duration=8
	ac_frame idx=6, duration=4
	ac_frame idx=5, duration=4
	ac_end

	.balign 4, 0
