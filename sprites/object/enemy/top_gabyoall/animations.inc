	animations gObjectAnimations_enemy_top_gabyoall
	.4byte .Lenemy_top_gabyoall_anim0
	.4byte .Lenemy_top_gabyoall_anim1
	.4byte .Lenemy_top_gabyoall_anim2
	.4byte .Lenemy_top_gabyoall_anim3

.Lenemy_top_gabyoall_anim0:
	ac_frame idx=0, duration=6
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=6
	ac_goto 0

.Lenemy_top_gabyoall_anim1:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_goto 0

.Lenemy_top_gabyoall_anim2:
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_end

.Lenemy_top_gabyoall_anim3:
	ac_frame idx=6, duration=5
	ac_frame idx=7, duration=6
	ac_frame idx=8, duration=7
	ac_frame idx=9, duration=8
	ac_end

	.balign 4, 0
