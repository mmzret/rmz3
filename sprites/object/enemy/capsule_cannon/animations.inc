	animations gObjectAnimations_enemy_capsule_cannon
	.4byte .Lenemy_capsule_cannon_anim0
	.4byte .Lenemy_capsule_cannon_anim1
	.4byte .Lenemy_capsule_cannon_anim2
	.4byte .Lenemy_capsule_cannon_anim3
	.4byte .Lenemy_capsule_cannon_anim4
	.4byte .Lenemy_capsule_cannon_anim5
	.4byte .Lenemy_capsule_cannon_anim6

.Lenemy_capsule_cannon_anim0:
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=4, duration=1
	ac_frame idx=3, duration=1
	ac_end

.Lenemy_capsule_cannon_anim1:
	ac_frame idx=3, duration=1
	ac_frame idx=2, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=0, duration=1
	ac_end

.Lenemy_capsule_cannon_anim2:
	ac_frame idx=2, duration=2
	ac_frame idx=5, duration=3
	ac_frame idx=3, duration=1
	ac_end

.Lenemy_capsule_cannon_anim3:
	ac_frame idx=6, duration=1
	ac_end

.Lenemy_capsule_cannon_anim4:
	ac_frame idx=7, duration=1
	ac_end

.Lenemy_capsule_cannon_anim5:
	ac_frame idx=8, duration=1
	ac_end

.Lenemy_capsule_cannon_anim6:
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=4, duration=1
	ac_frame idx=3, duration=40
	ac_frame idx=2, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=0, duration=1
	ac_end

	.balign 4, 0
