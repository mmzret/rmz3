	animations gCharaAnimations_omega_zero
	.4byte .Lomega_zero_anim0
	.4byte .Lomega_zero_anim1
	.4byte .Lomega_zero_anim2
	.4byte .Lomega_zero_anim3
	.4byte .Lomega_zero_anim4
	.4byte .Lomega_zero_anim5

.Lomega_zero_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=12
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=3
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_goto 4

.Lomega_zero_anim1:
	ac_frame idx=8, duration=4
	ac_frame idx=9, duration=4
	ac_frame idx=10, duration=4
	ac_end

.Lomega_zero_anim2:
	ac_frame idx=11, duration=2
	ac_frame idx=12, duration=2
	ac_goto 0

.Lomega_zero_anim3:
	ac_frame idx=13, duration=2
	ac_frame idx=11, duration=2
	ac_frame idx=13, duration=3
	ac_frame idx=12, duration=2
	ac_frame idx=13, duration=4
	ac_frame idx=11, duration=2
	ac_frame idx=13, duration=6
	ac_frame idx=12, duration=2
	ac_frame idx=13, duration=1
	ac_end

.Lomega_zero_anim4:
	ac_frame idx=13, duration=1
	ac_frame idx=14, duration=4
	ac_frame idx=15, duration=16
	ac_frame idx=16, duration=4
	ac_frame idx=17, duration=4
	ac_frame idx=18, duration=4
	ac_frame idx=19, duration=6
	ac_frame idx=20, duration=6
	ac_frame idx=21, duration=7
	ac_frame idx=22, duration=8
	ac_end

.Lomega_zero_anim5:
	ac_frame idx=23, duration=12
	ac_frame idx=24, duration=20
	ac_frame idx=23, duration=12
	ac_frame idx=25, duration=30
	ac_goto 0

	.balign 4, 0
