	animations gObjectAnimations_resistance_base_202
	.4byte .Lresistance_base_202_anim0
	.4byte .Lresistance_base_202_anim1

.Lresistance_base_202_anim0:
	ac_frame idx=0, duration=6
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=1, duration=6
	ac_frame idx=0, duration=6
	ac_frame idx=3, duration=6
	ac_frame idx=4, duration=6
	ac_frame idx=3, duration=6
	ac_goto 0

.Lresistance_base_202_anim1:
	ac_frame idx=0, duration=1
	ac_end

	.balign 4, 0
