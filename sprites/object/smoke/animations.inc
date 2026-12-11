	animations gObjectAnimations_smoke
	.4byte .Lsmoke_anim0
	.4byte .Lsmoke_anim1

.Lsmoke_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=8, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=9, duration=4
	ac_goto 3

.Lsmoke_anim1:
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_end

	.balign 4, 0
