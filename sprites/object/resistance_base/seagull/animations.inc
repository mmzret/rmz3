	animations gObjectAnimations_resistance_base_seagull
	.4byte .Lresistance_base_seagull_anim0
	.4byte .Lresistance_base_seagull_anim1
	.4byte .Lresistance_base_seagull_anim2

.Lresistance_base_seagull_anim0:
	ac_frame idx=1, duration=8
	ac_frame idx=2, duration=8
	ac_frame idx=3, duration=8
	ac_frame idx=0, duration=8
	ac_frame idx=1, duration=8
	ac_goto 1

.Lresistance_base_seagull_anim1:
	ac_frame idx=6, duration=8
	ac_frame idx=5, duration=8
	ac_frame idx=4, duration=8
	ac_end

.Lresistance_base_seagull_anim2:
	ac_frame idx=7, duration=8
	ac_frame idx=8, duration=8
	ac_frame idx=9, duration=8
	ac_frame idx=10, duration=8
	ac_goto 0

	.balign 4, 0
