	animations gObjectAnimations_enemy_icebon_icebon
	.4byte .Lenemy_icebon_icebon_anim0
	.4byte .Lenemy_icebon_icebon_anim1
	.4byte .Lenemy_icebon_icebon_anim2
	.4byte .Lenemy_icebon_icebon_anim3
	.4byte .Lenemy_icebon_icebon_anim4
	.4byte .Lenemy_icebon_icebon_anim5

.Lenemy_icebon_icebon_anim0:
	ac_frame idx=0, duration=5
	ac_frame idx=1, duration=5
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=1
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=1
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=1
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_goto 0

.Lenemy_icebon_icebon_anim1:
	ac_frame idx=3, duration=1
	ac_end

.Lenemy_icebon_icebon_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Lenemy_icebon_icebon_anim3:
	ac_frame idx=4, duration=1
	ac_end

.Lenemy_icebon_icebon_anim4:
	ac_frame idx=5, duration=1
	ac_end

.Lenemy_icebon_icebon_anim5:
	ac_frame idx=6, duration=1
	ac_end

	.balign 4, 0
