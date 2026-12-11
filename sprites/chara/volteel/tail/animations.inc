	animations gCharaAnimations_volteel_tail
	.4byte .Lvolteel_tail_anim0
	.4byte .Lvolteel_tail_anim1
	.4byte .Lvolteel_tail_anim2
	.4byte .Lvolteel_tail_anim3
	.4byte .Lvolteel_tail_anim4
	.4byte .Lvolteel_tail_anim5
	.4byte .Lvolteel_tail_anim6
	.4byte .Lvolteel_tail_anim7

.Lvolteel_tail_anim0:
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_goto 4

.Lvolteel_tail_anim1:
	ac_frame idx=8, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=11, duration=2
	ac_goto 0

.Lvolteel_tail_anim2:
	ac_frame idx=12, duration=4
	ac_frame idx=13, duration=4
	ac_frame idx=14, duration=4
	ac_end

.Lvolteel_tail_anim3:
	ac_frame idx=15, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=16, duration=2
	ac_frame idx=14, duration=2
	ac_goto 0

.Lvolteel_tail_anim4:
	ac_frame idx=13, duration=4
	ac_frame idx=12, duration=4
	ac_end

.Lvolteel_tail_anim5:
	ac_frame idx=17, duration=4
	ac_frame idx=18, duration=4
	ac_frame idx=19, duration=4
	ac_end

.Lvolteel_tail_anim6:
	ac_frame idx=20, duration=2
	ac_frame idx=19, duration=2
	ac_frame idx=21, duration=2
	ac_frame idx=19, duration=2
	ac_goto 0

.Lvolteel_tail_anim7:
	ac_frame idx=18, duration=4
	ac_frame idx=17, duration=4
	ac_end

	.balign 4, 0
