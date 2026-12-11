	animations gObjectAnimations_resistance_alouette
	.4byte .Lresistance_alouette_anim0
	.4byte .Lresistance_alouette_anim1
	.4byte .Lresistance_alouette_anim2
	.4byte .Lresistance_alouette_anim3

.Lresistance_alouette_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lresistance_alouette_anim1:
	ac_frame idx=1, duration=10
	ac_frame idx=2, duration=12
	ac_frame idx=3, duration=10
	ac_frame idx=4, duration=12
	ac_goto 0

.Lresistance_alouette_anim2:
	ac_frame idx=5, duration=1
	ac_end

.Lresistance_alouette_anim3:
	ac_frame idx=6, duration=10
	ac_frame idx=7, duration=12
	ac_frame idx=8, duration=10
	ac_frame idx=9, duration=12
	ac_goto 0

	.balign 4, 0
