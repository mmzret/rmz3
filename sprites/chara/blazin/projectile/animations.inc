	animations gCharaAnimations_blazin_projectile
	.4byte .Lblazin_projectile_anim0
	.4byte .Lblazin_projectile_anim1
	.4byte .Lblazin_projectile_anim2
	.4byte .Lblazin_projectile_anim3
	.4byte .Lblazin_projectile_anim4
	.4byte .Lblazin_projectile_anim5

.Lblazin_projectile_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_goto 4

.Lblazin_projectile_anim1:
	ac_frame idx=8, duration=4
	ac_frame idx=9, duration=4
	ac_frame idx=10, duration=4
	ac_frame idx=11, duration=4
	ac_goto 0

.Lblazin_projectile_anim2:
	ac_frame idx=12, duration=2
	ac_frame idx=13, duration=2
	ac_frame idx=14, duration=2
	ac_goto 0

.Lblazin_projectile_anim3:
	ac_frame idx=15, duration=4
	ac_frame idx=16, duration=4
	ac_frame idx=17, duration=4
	ac_frame idx=18, duration=4
	ac_frame idx=19, duration=4
	ac_frame idx=20, duration=4
	ac_end

.Lblazin_projectile_anim4:
	ac_frame idx=21, duration=6
	ac_frame idx=22, duration=6
	ac_frame idx=23, duration=6
	ac_frame idx=24, duration=6
	ac_goto 0

.Lblazin_projectile_anim5:
	ac_frame idx=25, duration=4
	ac_frame idx=26, duration=4
	ac_frame idx=27, duration=4
	ac_goto 0

	.balign 4, 0
