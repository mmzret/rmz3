	animations gObjectAnimations_copy_x_reflect_laser
	.4byte .Lcopy_x_reflect_laser_anim0
	.4byte .Lcopy_x_reflect_laser_anim1

.Lcopy_x_reflect_laser_anim0:
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_goto 0

.Lcopy_x_reflect_laser_anim1:
	ac_frame idx=8, duration=1
	ac_frame idx=9, duration=1
	ac_frame idx=10, duration=1
	ac_frame idx=11, duration=1
	ac_frame idx=12, duration=1
	ac_frame idx=13, duration=1
	ac_frame idx=14, duration=1
	ac_frame idx=15, duration=1
	ac_end

	.balign 4, 0
