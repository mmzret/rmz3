	animations gObjectAnimations_resistance_andrew
	.4byte .Lresistance_andrew_anim0
	.4byte .Lresistance_andrew_anim1

.Lresistance_andrew_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lresistance_andrew_anim1:
	ac_frame idx=1, duration=14
	ac_frame idx=2, duration=15
	ac_frame idx=3, duration=14
	ac_frame idx=4, duration=15
	ac_goto 0

	.balign 4, 0
