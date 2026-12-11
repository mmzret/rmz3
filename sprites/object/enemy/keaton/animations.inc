	animations gObjectAnimations_enemy_keaton
	.4byte .Lenemy_keaton_anim0
	.4byte .Lenemy_keaton_anim1
	.4byte .Lenemy_keaton_anim2
	.4byte .Lenemy_keaton_anim3
	.4byte .Lenemy_keaton_anim4
	.4byte .Lenemy_keaton_anim5
	.4byte .Lenemy_keaton_anim6

.Lenemy_keaton_anim0:
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_goto 0

.Lenemy_keaton_anim1:
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=1
	ac_frame idx=2, duration=1
	ac_goto 0

.Lenemy_keaton_anim2:
	ac_frame idx=3, duration=1
	ac_end

.Lenemy_keaton_anim3:
	ac_frame idx=4, duration=1
	ac_end

.Lenemy_keaton_anim4:
	ac_frame idx=5, duration=1
	ac_end

.Lenemy_keaton_anim5:
	ac_frame idx=6, duration=1
	ac_end

.Lenemy_keaton_anim6:
	ac_frame idx=7, duration=1
	ac_end

	.balign 4, 0
