	animations gObjectAnimations_resistance_cerveau
	.4byte .Lresistance_cerveau_anim0
	.4byte .Lresistance_cerveau_anim1
	.4byte .Lresistance_cerveau_anim2
	.4byte .Lresistance_cerveau_anim3

.Lresistance_cerveau_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lresistance_cerveau_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Lresistance_cerveau_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Lresistance_cerveau_anim3:
	ac_frame idx=3, duration=13
	ac_frame idx=4, duration=14
	ac_frame idx=5, duration=13
	ac_frame idx=6, duration=14
	ac_goto 0

	.balign 4, 0
