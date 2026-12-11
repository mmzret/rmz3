	animations gObjectAnimations_lever_switch_yellow
	.4byte .Llever_switch_yellow_anim0
	.4byte .Llever_switch_yellow_anim1
	.4byte .Llever_switch_yellow_anim2
	.4byte .Llever_switch_yellow_anim3
	.4byte .Llever_switch_yellow_anim4

.Llever_switch_yellow_anim0:
	ac_frame idx=2, duration=1
	ac_end

.Llever_switch_yellow_anim1:
	ac_frame idx=2, duration=1
	ac_end

.Llever_switch_yellow_anim2:
	ac_frame idx=4, duration=1
	ac_end

.Llever_switch_yellow_anim3:
	ac_frame idx=1, duration=3
	ac_frame idx=0, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_end

.Llever_switch_yellow_anim4:
	ac_frame idx=3, duration=3
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_end

	.balign 4, 0
