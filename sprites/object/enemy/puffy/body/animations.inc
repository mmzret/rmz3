	animations gObjectAnimations_enemy_puffy_body
	.4byte .Lenemy_puffy_body_anim0
	.4byte .Lenemy_puffy_body_anim1

.Lenemy_puffy_body_anim0:
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_goto 0

.Lenemy_puffy_body_anim1:
	ac_frame idx=6, duration=1
	ac_end

	.balign 4, 0
