	animations gObjectAnimations_enemy_shelluno
	.4byte .Lenemy_shelluno_anim0
	.4byte .Lenemy_shelluno_anim1
	.4byte .Lenemy_shelluno_anim2
	.4byte .Lenemy_shelluno_anim3
	.4byte .Lenemy_shelluno_anim4
	.4byte .Lenemy_shelluno_anim5
	.4byte .Lenemy_shelluno_anim6
	.4byte .Lenemy_shelluno_anim7
	.4byte .Lenemy_shelluno_anim8
	.4byte .Lenemy_shelluno_anim9
	.4byte .Lenemy_shelluno_anim10
	.4byte .Lenemy_shelluno_anim11

.Lenemy_shelluno_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lenemy_shelluno_anim1:
	ac_frame idx=1, duration=5
	ac_frame idx=2, duration=5
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=3
	ac_end

.Lenemy_shelluno_anim2:
	ac_frame idx=1, duration=2
	ac_end

.Lenemy_shelluno_anim3:
	ac_frame idx=1, duration=4
	ac_end

.Lenemy_shelluno_anim4:
	ac_frame idx=4, duration=1
	ac_end

.Lenemy_shelluno_anim5:
	ac_frame idx=5, duration=1
	ac_end

.Lenemy_shelluno_anim6:
	ac_frame idx=6, duration=1
	ac_end

.Lenemy_shelluno_anim7:
	ac_frame idx=7, duration=1
	ac_end

.Lenemy_shelluno_anim8:
	ac_frame idx=8, duration=1
	ac_end

.Lenemy_shelluno_anim9:
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_goto 0

.Lenemy_shelluno_anim10:
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_end

.Lenemy_shelluno_anim11:
	ac_frame idx=0, duration=20
	ac_frame idx=1, duration=5
	ac_frame idx=2, duration=5
	ac_frame idx=1, duration=2
	ac_goto 0

	.balign 4, 0
