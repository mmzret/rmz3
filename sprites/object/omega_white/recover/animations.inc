	animations gObjectAnimations_omega_white_recover
	.4byte .Lomega_white_recover_anim0
	.4byte .Lomega_white_recover_anim1

.Lomega_white_recover_anim0:
	ac_frame idx=0, duration=40
	ac_frame idx=1, duration=20
	ac_frame idx=3, duration=10
	ac_frame idx=0, duration=20
	ac_frame idx=1, duration=10
	ac_frame idx=0, duration=20
	ac_frame idx=3, duration=40
	ac_frame idx=1, duration=40
	ac_frame idx=0, duration=20
	ac_frame idx=3, duration=10
	ac_goto 0

.Lomega_white_recover_anim1:
	ac_frame idx=0, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_goto 0

	.balign 4, 0
