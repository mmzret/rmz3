	animations gObjectAnimations_128
	.4byte .L128_anim0
	.4byte .L128_anim1
	.4byte .L128_anim2
	.4byte .L128_anim3
	.4byte .L128_anim4
	.4byte .L128_anim5
	.4byte .L128_anim6
	.4byte .L128_anim7
	.4byte .L128_anim8
	.4byte .L128_anim9
	.4byte .L128_anim10

.L128_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=3, duration=2
	ac_goto 0

.L128_anim1:
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_goto 2

.L128_anim2:
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=2
	ac_frame idx=11, duration=2
	ac_frame idx=12, duration=2
	ac_frame idx=11, duration=2
	ac_frame idx=13, duration=2
	ac_goto 3

.L128_anim3:
	ac_frame idx=11, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=9, duration=3
	ac_frame idx=8, duration=3
	ac_end

.L128_anim4:
	ac_frame idx=1, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=16, duration=3
	ac_frame idx=17, duration=3
	ac_frame idx=18, duration=4
	ac_end

.L128_anim5:
	ac_frame idx=19, duration=2
	ac_frame idx=20, duration=2
	ac_goto 0

.L128_anim6:
	ac_frame idx=21, duration=2
	ac_frame idx=22, duration=2
	ac_frame idx=23, duration=2
	ac_frame idx=24, duration=3
	ac_end

.L128_anim7:
	ac_frame idx=1, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=25, duration=2
	ac_frame idx=26, duration=2
	ac_frame idx=4, duration=1
	ac_frame idx=27, duration=2
	ac_frame idx=5, duration=1
	ac_frame idx=28, duration=2
	ac_frame idx=6, duration=1
	ac_frame idx=29, duration=2
	ac_frame idx=7, duration=1
	ac_goto 3

.L128_anim8:
	ac_frame idx=1, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=25, duration=2
	ac_frame idx=26, duration=2
	ac_frame idx=30, duration=2
	ac_frame idx=4, duration=1
	ac_frame idx=31, duration=2
	ac_frame idx=5, duration=1
	ac_frame idx=32, duration=2
	ac_frame idx=6, duration=1
	ac_frame idx=33, duration=2
	ac_frame idx=7, duration=1
	ac_goto 4

.L128_anim9:
	ac_frame idx=34, duration=2
	ac_frame idx=35, duration=2
	ac_goto 0

.L128_anim10:
	ac_frame idx=18, duration=4
	ac_frame idx=17, duration=3
	ac_frame idx=16, duration=3
	ac_frame idx=15, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=1, duration=2
	ac_end

	.balign 4, 0
