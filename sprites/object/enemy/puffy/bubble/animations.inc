	animations gObjectAnimations_enemy_puffy_bubble
	.4byte .Lenemy_puffy_bubble_anim0
	.4byte .Lenemy_puffy_bubble_anim1
	.4byte .Lenemy_puffy_bubble_anim2
	.4byte .Lenemy_puffy_bubble_anim3
	.4byte .Lenemy_puffy_bubble_anim4

.Lenemy_puffy_bubble_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=5
	ac_frame idx=2, duration=6
	ac_frame idx=3, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=4, duration=6
	ac_goto 2

.Lenemy_puffy_bubble_anim1:
	ac_frame idx=5, duration=3
	ac_frame idx=6, duration=4
	ac_end

.Lenemy_puffy_bubble_anim2:
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=5
	ac_frame idx=9, duration=7
	ac_frame idx=10, duration=7
	ac_frame idx=9, duration=7
	ac_frame idx=11, duration=7
	ac_goto 2

.Lenemy_puffy_bubble_anim3:
	ac_frame idx=8, duration=5
	ac_frame idx=7, duration=4
	ac_end

.Lenemy_puffy_bubble_anim4:
	ac_frame idx=12, duration=4
	ac_frame idx=13, duration=1
	ac_frame idx=14, duration=6
	ac_frame idx=15, duration=7
	ac_frame idx=16, duration=6
	ac_frame idx=17, duration=6
	ac_frame idx=18, duration=5
	ac_end

	.balign 4, 0
