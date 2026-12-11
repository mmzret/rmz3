	animations gObjectAnimations_enemy_turtloid_s
	.4byte .Lenemy_turtloid_s_anim0
	.4byte .Lenemy_turtloid_s_anim1
	.4byte .Lenemy_turtloid_s_anim2
	.4byte .Lenemy_turtloid_s_anim3
	.4byte .Lenemy_turtloid_s_anim4
	.4byte .Lenemy_turtloid_s_anim5

.Lenemy_turtloid_s_anim0:
	ac_frame idx=0, duration=5
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=5
	ac_frame idx=5, duration=1
	ac_end

.Lenemy_turtloid_s_anim1:
	ac_frame idx=5, duration=1
	ac_frame idx=4, duration=5
	ac_frame idx=3, duration=3
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=3
	ac_frame idx=0, duration=5
	ac_end

.Lenemy_turtloid_s_anim2:
	ac_frame idx=6, duration=9
	ac_frame idx=7, duration=8
	ac_frame idx=8, duration=7
	ac_frame idx=9, duration=6
	ac_frame idx=10, duration=5
	ac_frame idx=11, duration=6
	ac_frame idx=12, duration=7
	ac_frame idx=13, duration=8
	ac_frame idx=14, duration=9
	ac_goto 0

.Lenemy_turtloid_s_anim3:
	ac_frame idx=15, duration=2
	ac_frame idx=16, duration=2
	ac_goto 0

.Lenemy_turtloid_s_anim4:
	ac_frame idx=17, duration=2
	ac_frame idx=18, duration=2
	ac_frame idx=19, duration=2
	ac_frame idx=20, duration=2
	ac_frame idx=21, duration=2
	ac_frame idx=22, duration=2
	ac_frame idx=23, duration=3
	ac_frame idx=24, duration=3
	ac_frame idx=25, duration=2
	ac_end

.Lenemy_turtloid_s_anim5:
	ac_frame idx=25, duration=2
	ac_frame idx=24, duration=3
	ac_frame idx=23, duration=3
	ac_frame idx=22, duration=2
	ac_frame idx=21, duration=2
	ac_frame idx=20, duration=2
	ac_frame idx=19, duration=2
	ac_frame idx=18, duration=3
	ac_frame idx=17, duration=3
	ac_frame idx=26, duration=3
	ac_end

	.balign 4, 0
