	animations gObjectAnimations_copy_x_charge_effect
	.4byte .Lcopy_x_charge_effect_anim0
	.4byte .Lcopy_x_charge_effect_anim1

.Lcopy_x_charge_effect_anim0:
	ac_frame idx=0, duration=5
	ac_frame idx=1, duration=5
	ac_goto 0

.Lcopy_x_charge_effect_anim1:
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=8, duration=3
	ac_goto 0

	.balign 4, 0
