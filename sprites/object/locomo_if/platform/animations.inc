	animations gObjectAnimations_locomo_if_platform
	.4byte .Llocomo_if_platform_anim0
	.4byte .Llocomo_if_platform_anim1

.Llocomo_if_platform_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Llocomo_if_platform_anim1:
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=4
	ac_goto 0

	.balign 4, 0
