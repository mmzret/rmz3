	animations gObjectAnimations_locomo_if_flame
	.4byte .Llocomo_if_flame_anim0
	.4byte .Llocomo_if_flame_anim1

.Llocomo_if_flame_anim0:
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_goto 2

.Llocomo_if_flame_anim1:
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=3
	ac_frame idx=11, duration=3
	ac_end

	.balign 4, 0
