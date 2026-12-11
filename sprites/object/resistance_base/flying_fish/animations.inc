	animations gObjectAnimations_resistance_base_flying_fish
	.4byte .Lresistance_base_flying_fish_anim0
	.4byte .Lresistance_base_flying_fish_anim1
	.4byte .Lresistance_base_flying_fish_anim2

.Lresistance_base_flying_fish_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_goto 0

.Lresistance_base_flying_fish_anim1:
	ac_frame idx=2, duration=5
	ac_frame idx=3, duration=5
	ac_frame idx=4, duration=5
	ac_end

.Lresistance_base_flying_fish_anim2:
	ac_frame idx=5, duration=1
	ac_end

	.balign 4, 0
