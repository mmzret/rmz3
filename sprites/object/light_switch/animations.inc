	animations gObjectAnimations_light_switch
	.4byte .Llight_switch_anim0
	.4byte .Llight_switch_anim1

.Llight_switch_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Llight_switch_anim1:
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=0, duration=1
	ac_end

	.balign 4, 0
