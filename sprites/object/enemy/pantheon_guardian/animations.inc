	animations gObjectAnimations_enemy_pantheon_guardian
	.4byte .Lenemy_pantheon_guardian_anim0
	.4byte .Lenemy_pantheon_guardian_anim1
	.4byte .Lenemy_pantheon_guardian_anim2
	.4byte .Lenemy_pantheon_guardian_anim3
	.4byte .Lenemy_pantheon_guardian_anim4
	.4byte .Lenemy_pantheon_guardian_anim5
	.4byte .Lenemy_pantheon_guardian_anim6
	.4byte .Lenemy_pantheon_guardian_anim7
	.4byte .Lenemy_pantheon_guardian_anim8
	.4byte .Lenemy_pantheon_guardian_anim9

.Lenemy_pantheon_guardian_anim0:
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=2, duration=10
	ac_goto 0

.Lenemy_pantheon_guardian_anim1:
	ac_frame idx=3, duration=10
	ac_frame idx=4, duration=12
	ac_frame idx=5, duration=10
	ac_frame idx=6, duration=10
	ac_frame idx=7, duration=12
	ac_frame idx=8, duration=10
	ac_goto 0

.Lenemy_pantheon_guardian_anim2:
	ac_frame idx=9, duration=8
	ac_frame idx=10, duration=6
	ac_end

.Lenemy_pantheon_guardian_anim3:
	ac_frame idx=11, duration=4
	ac_frame idx=12, duration=4
	ac_frame idx=13, duration=4
	ac_goto 0

.Lenemy_pantheon_guardian_anim4:
	ac_frame idx=15, duration=8
	ac_end

.Lenemy_pantheon_guardian_anim5:
	ac_frame idx=14, duration=1
	ac_end

.Lenemy_pantheon_guardian_anim6:
	ac_frame idx=16, duration=1
	ac_end

.Lenemy_pantheon_guardian_anim7:
	ac_frame idx=17, duration=1
	ac_end

.Lenemy_pantheon_guardian_anim8:
	ac_frame idx=18, duration=1
	ac_end

.Lenemy_pantheon_guardian_anim9:
	ac_frame idx=19, duration=1
	ac_end

	.balign 4, 0
