	animations gObjectAnimations_prologue_mob
	.4byte .Lprologue_mob_anim0
	.4byte .Lprologue_mob_anim1
	.4byte .Lprologue_mob_anim2

.Lprologue_mob_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lprologue_mob_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Lprologue_mob_anim2:
	ac_frame idx=2, duration=18
	ac_frame idx=3, duration=21
	ac_frame idx=4, duration=18
	ac_frame idx=5, duration=21
	ac_goto 0

	.balign 4, 0
