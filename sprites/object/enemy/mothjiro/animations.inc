	animations gObjectAnimations_enemy_mothjiro
	.4byte .Lenemy_mothjiro_anim0
	.4byte .Lenemy_mothjiro_anim1
	.4byte .Lenemy_mothjiro_anim2
	.4byte .Lenemy_mothjiro_anim3
	.4byte .Lenemy_mothjiro_anim4
	.4byte .Lenemy_mothjiro_anim5
	.4byte .Lenemy_mothjiro_anim6

.Lenemy_mothjiro_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=2, duration=1
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=1
	ac_goto 0

.Lenemy_mothjiro_anim1:
	ac_frame idx=3, duration=1
	ac_end

.Lenemy_mothjiro_anim2:
	ac_frame idx=4, duration=1
	ac_end

.Lenemy_mothjiro_anim3:
	ac_frame idx=5, duration=8
	ac_frame idx=6, duration=8
	ac_frame idx=7, duration=8
	ac_frame idx=8, duration=8
	ac_goto 0

.Lenemy_mothjiro_anim4:
	ac_frame idx=9, duration=1
	ac_end

.Lenemy_mothjiro_anim5:
	ac_frame idx=10, duration=1
	ac_end

.Lenemy_mothjiro_anim6:
	ac_frame idx=11, duration=1
	ac_end

	.balign 4, 0
