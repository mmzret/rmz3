	animations gObjectAnimations_iceblock
	.4byte .Liceblock_anim0
	.4byte .Liceblock_anim1
	.4byte .Liceblock_anim2
	.4byte .Liceblock_anim3

.Liceblock_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Liceblock_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Liceblock_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Liceblock_anim3:
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=8, duration=1
	ac_end

	.balign 4, 0
