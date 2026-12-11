	animations gObjectAnimations_fish_crab
	.4byte .Lfish_crab_anim0
	.4byte .Lfish_crab_anim1

.Lfish_crab_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lfish_crab_anim1:
	ac_frame idx=1, duration=15
	ac_frame idx=0, duration=15
	ac_goto 0

	.balign 4, 0
