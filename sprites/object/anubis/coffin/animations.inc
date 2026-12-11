	animations gObjectAnimations_anubis_coffin
	.4byte .Lanubis_coffin_anim0
	.4byte .Lanubis_coffin_anim1
	.4byte .Lanubis_coffin_anim2
	.4byte .Lanubis_coffin_anim3
	.4byte .Lanubis_coffin_anim4

.Lanubis_coffin_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lanubis_coffin_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Lanubis_coffin_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Lanubis_coffin_anim3:
	ac_frame idx=3, duration=1
	ac_end

.Lanubis_coffin_anim4:
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=8, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=11, duration=2
	ac_goto 0

	.balign 4, 0
