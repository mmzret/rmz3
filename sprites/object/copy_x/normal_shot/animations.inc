	animations gObjectAnimations_copy_x_normal_shot
	.4byte .Lcopy_x_normal_shot_anim0
	.4byte .Lcopy_x_normal_shot_anim1

.Lcopy_x_normal_shot_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_goto 0

.Lcopy_x_normal_shot_anim1:
	ac_frame idx=4, duration=5
	ac_frame idx=5, duration=5
	ac_frame idx=6, duration=5
	ac_frame idx=7, duration=5
	ac_goto 0

	.balign 4, 0
