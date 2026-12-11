	animations gObjectAnimations_area_x2_platform
	.4byte .Larea_x2_platform_anim0
	.4byte .Larea_x2_platform_anim1

.Larea_x2_platform_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Larea_x2_platform_anim1:
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_goto 0

	.balign 4, 0
