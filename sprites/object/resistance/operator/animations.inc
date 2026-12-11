	animations gObjectAnimations_resistance_operator
	.4byte .Lresistance_operator_anim0
	.4byte .Lresistance_operator_anim1

.Lresistance_operator_anim0:
	ac_frame idx=0, duration=12
	ac_frame idx=1, duration=12
	ac_goto 0

.Lresistance_operator_anim1:
	ac_frame idx=2, duration=12
	ac_frame idx=3, duration=12
	ac_goto 0

	.balign 4, 0
