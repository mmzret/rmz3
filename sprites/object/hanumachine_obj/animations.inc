	animations gObjectAnimations_hanumachine_obj
	.4byte .Lhanumachine_obj_anim0
	.4byte .Lhanumachine_obj_anim1
	.4byte .Lhanumachine_obj_anim2
	.4byte .Lhanumachine_obj_anim3
	.4byte .Lhanumachine_obj_anim4
	.4byte .Lhanumachine_obj_anim5
	.4byte .Lhanumachine_obj_anim6

.Lhanumachine_obj_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_goto 0

.Lhanumachine_obj_anim1:
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_goto 0

.Lhanumachine_obj_anim2:
	ac_frame idx=8, duration=1
	ac_end

.Lhanumachine_obj_anim3:
	ac_frame idx=9, duration=1
	ac_end

.Lhanumachine_obj_anim4:
	ac_frame idx=10, duration=1
	ac_end

.Lhanumachine_obj_anim5:
	ac_frame idx=11, duration=4
	ac_frame idx=12, duration=2
	ac_end

.Lhanumachine_obj_anim6:
	ac_frame idx=13, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=16, duration=2
	ac_end

	.balign 4, 0
