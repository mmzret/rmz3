	animations gObjectAnimations_enemy_carryarm
	.4byte .Lenemy_carryarm_anim0
	.4byte .Lenemy_carryarm_anim1
	.4byte .Lenemy_carryarm_anim2
	.4byte .Lenemy_carryarm_anim3
	.4byte .Lenemy_carryarm_anim4
	.4byte .Lenemy_carryarm_anim5

.Lenemy_carryarm_anim0:
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_goto 0

.Lenemy_carryarm_anim1:
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=3
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=2
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_goto 6

.Lenemy_carryarm_anim2:
	ac_frame idx=11, duration=1
	ac_end

.Lenemy_carryarm_anim3:
	ac_frame idx=12, duration=1
	ac_end

.Lenemy_carryarm_anim4:
	ac_frame idx=13, duration=1
	ac_end

.Lenemy_carryarm_anim5:
	ac_frame idx=14, duration=1
	ac_end

	.balign 4, 0
