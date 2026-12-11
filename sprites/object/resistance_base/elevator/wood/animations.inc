	animations gObjectAnimations_resistance_base_elevator_wood
	.4byte .Lresistance_base_elevator_wood_anim0
	.4byte .Lresistance_base_elevator_wood_anim1
	.4byte .Lresistance_base_elevator_wood_anim2

.Lresistance_base_elevator_wood_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lresistance_base_elevator_wood_anim1:
	ac_frame idx=3, duration=1
	ac_end

.Lresistance_base_elevator_wood_anim2:
	ac_frame idx=0, duration=6
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=6
	ac_goto 0

	.balign 4, 0
