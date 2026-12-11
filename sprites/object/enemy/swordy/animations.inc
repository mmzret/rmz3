	animations gObjectAnimations_enemy_swordy
	.4byte .Lenemy_swordy_anim0
	.4byte .Lenemy_swordy_anim1
	.4byte .Lenemy_swordy_anim2

.Lenemy_swordy_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_goto 0

.Lenemy_swordy_anim1:
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=8, duration=3
	ac_goto 3

.Lenemy_swordy_anim2:
	ac_frame idx=9, duration=1
	ac_end

	.balign 4, 0
