	animations gObjectAnimations_missile_platform
	.4byte .Lmissile_platform_anim0
	.4byte .Lmissile_platform_anim1

.Lmissile_platform_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lmissile_platform_anim1:
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=3, duration=6
	ac_frame idx=4, duration=6
	ac_frame idx=0, duration=12
	ac_goto 0

	.balign 4, 0
