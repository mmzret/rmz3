	animations gObjectAnimations_enemy_claveker
	.4byte .Lenemy_claveker_anim0
	.4byte .Lenemy_claveker_anim1
	.4byte .Lenemy_claveker_anim2
	.4byte .Lenemy_claveker_anim3
	.4byte .Lenemy_claveker_anim4
	.4byte .Lenemy_claveker_anim5
	.4byte .Lenemy_claveker_anim6
	.4byte .Lenemy_claveker_anim7
	.4byte .Lenemy_claveker_anim8
	.4byte .Lenemy_claveker_anim9
	.4byte .Lenemy_claveker_anim10
	.4byte .Lenemy_claveker_anim11

.Lenemy_claveker_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lenemy_claveker_anim1:
	ac_frame idx=15, duration=3
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=3
	ac_frame idx=11, duration=3
	ac_frame idx=12, duration=3
	ac_frame idx=13, duration=3
	ac_frame idx=14, duration=3
	ac_goto 0

.Lenemy_claveker_anim2:
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=8
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=1
	ac_end

.Lenemy_claveker_anim3:
	ac_frame idx=5, duration=2
	ac_frame idx=4, duration=1
	ac_end

.Lenemy_claveker_anim4:
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_end

.Lenemy_claveker_anim5:
	ac_frame idx=16, duration=1
	ac_end

.Lenemy_claveker_anim6:
	ac_frame idx=17, duration=1
	ac_end

.Lenemy_claveker_anim7:
	ac_frame idx=18, duration=1
	ac_end

.Lenemy_claveker_anim8:
	ac_frame idx=19, duration=1
	ac_end

.Lenemy_claveker_anim9:
	ac_frame idx=20, duration=1
	ac_end

.Lenemy_claveker_anim10:
	ac_frame idx=21, duration=2
	ac_frame idx=22, duration=2
	ac_goto 0

.Lenemy_claveker_anim11:
	ac_frame idx=0, duration=10
	ac_frame idx=23, duration=8
	ac_frame idx=24, duration=10
	ac_frame idx=23, duration=8
	ac_goto 0

	.balign 4, 0
