	animations gObjectAnimations_resistance_mob
	.4byte .Lresistance_mob_anim0
	.4byte .Lresistance_mob_anim1
	.4byte .Lresistance_mob_anim2
	.4byte .Lresistance_mob_anim3
	.4byte .Lresistance_mob_anim4
	.4byte .Lresistance_mob_anim5
	.4byte .Lresistance_mob_anim6
	.4byte .Lresistance_mob_anim7
	.4byte .Lresistance_mob_anim8
	.4byte .Lresistance_mob_anim9

.Lresistance_mob_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lresistance_mob_anim1:
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=5
	ac_goto 0

.Lresistance_mob_anim2:
	ac_frame idx=3, duration=8
	ac_frame idx=4, duration=9
	ac_frame idx=5, duration=8
	ac_frame idx=6, duration=9
	ac_goto 0

.Lresistance_mob_anim3:
	ac_frame idx=7, duration=6
	ac_frame idx=8, duration=7
	ac_frame idx=9, duration=1
	ac_end

.Lresistance_mob_anim4:
	ac_frame idx=9, duration=1
	ac_end

.Lresistance_mob_anim5:
	ac_frame idx=10, duration=1
	ac_end

.Lresistance_mob_anim6:
	ac_frame idx=11, duration=4
	ac_frame idx=12, duration=5
	ac_goto 0

.Lresistance_mob_anim7:
	ac_frame idx=13, duration=8
	ac_frame idx=14, duration=9
	ac_frame idx=15, duration=8
	ac_frame idx=16, duration=9
	ac_goto 0

.Lresistance_mob_anim8:
	ac_frame idx=17, duration=6
	ac_frame idx=18, duration=7
	ac_frame idx=19, duration=1
	ac_end

.Lresistance_mob_anim9:
	ac_frame idx=19, duration=1
	ac_end

	.balign 4, 0
