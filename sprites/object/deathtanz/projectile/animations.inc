	animations gObjectAnimations_deathtanz_projectile
	.4byte .Ldeathtanz_projectile_anim0
	.4byte .Ldeathtanz_projectile_anim1
	.4byte .Ldeathtanz_projectile_anim2
	.4byte .Ldeathtanz_projectile_anim3
	.4byte .Ldeathtanz_projectile_anim4

.Ldeathtanz_projectile_anim0:
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=1
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=1
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=1
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=1
	ac_frame idx=7, duration=2
	ac_end

.Ldeathtanz_projectile_anim1:
	ac_frame idx=11, duration=2
	ac_frame idx=10, duration=1
	ac_frame idx=9, duration=2
	ac_frame idx=8, duration=1
	ac_goto 0

.Ldeathtanz_projectile_anim2:
	ac_frame idx=12, duration=2
	ac_frame idx=13, duration=2
	ac_end

.Ldeathtanz_projectile_anim3:
	ac_frame idx=13, duration=2
	ac_frame idx=12, duration=2
	ac_end

.Ldeathtanz_projectile_anim4:
	ac_frame idx=14, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=16, duration=2
	ac_frame idx=17, duration=2
	ac_goto 4

	.balign 4, 0
