	animations gObjectAnimations_resistance_perroquiet
	.4byte .Lresistance_perroquiet_anim0
	.4byte .Lresistance_perroquiet_anim1

.Lresistance_perroquiet_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lresistance_perroquiet_anim1:
	ac_frame idx=1, duration=11
	ac_frame idx=2, duration=10
	ac_frame idx=3, duration=11
	ac_frame idx=4, duration=10
	ac_goto 0

	.balign 4, 0
