	animations gObjectAnimations_anubis_rod
	.4byte .Lanubis_rod_anim0
	.4byte .Lanubis_rod_anim1

.Lanubis_rod_anim0:
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=2, duration=10
	ac_frame idx=3, duration=10
	ac_goto 0

.Lanubis_rod_anim1:
	ac_frame idx=0, duration=1
	ac_end

	.balign 4, 0
