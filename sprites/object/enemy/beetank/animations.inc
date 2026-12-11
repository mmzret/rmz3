	animations gObjectAnimations_enemy_beetank
	.4byte .Lenemy_beetank_anim0
	.4byte .Lenemy_beetank_anim1
	.4byte .Lenemy_beetank_anim2
	.4byte .Lenemy_beetank_anim3

.Lenemy_beetank_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lenemy_beetank_anim1:
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=5
	ac_frame idx=4, duration=5
	ac_frame idx=5, duration=4
	ac_end

.Lenemy_beetank_anim2:
	ac_frame idx=6, duration=1
	ac_end

.Lenemy_beetank_anim3:
	ac_frame idx=7, duration=1
	ac_end

	.balign 4, 0
