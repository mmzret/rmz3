	animations gCharaAnimations_weil
	.4byte .Lweil_anim0
	.4byte .Lweil_anim1
	.4byte .Lweil_anim2
	.4byte .Lweil_anim3
	.4byte .Lweil_anim4
	.4byte .Lweil_anim5
	.4byte .Lweil_anim6
	.4byte .Lweil_anim7

.Lweil_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lweil_anim1:
	ac_frame idx=0, duration=10
	ac_frame idx=5, duration=10
	ac_frame idx=11, duration=10
	ac_frame idx=15, duration=10
	ac_goto 0

.Lweil_anim2:
	ac_frame idx=1, duration=10
	ac_frame idx=6, duration=10
	ac_frame idx=12, duration=10
	ac_frame idx=16, duration=10
	ac_end

.Lweil_anim3:
	ac_frame idx=2, duration=10
	ac_frame idx=7, duration=10
	ac_frame idx=13, duration=10
	ac_frame idx=17, duration=10
	ac_goto 0

.Lweil_anim4:
	ac_frame idx=2, duration=10
	ac_frame idx=8, duration=10
	ac_frame idx=12, duration=10
	ac_frame idx=18, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=5, duration=10
	ac_frame idx=11, duration=10
	ac_frame idx=15, duration=10
	ac_end

.Lweil_anim5:
	ac_frame idx=3, duration=10
	ac_frame idx=9, duration=10
	ac_frame idx=14, duration=10
	ac_frame idx=19, duration=10
	ac_frame idx=4, duration=10
	ac_goto 1

.Lweil_anim6:
	ac_frame idx=4, duration=10
	ac_frame idx=10, duration=10
	ac_frame idx=14, duration=10
	ac_frame idx=20, duration=10
	ac_goto 0

.Lweil_anim7:
	ac_frame idx=3, duration=10
	ac_frame idx=5, duration=10
	ac_frame idx=11, duration=10
	ac_frame idx=15, duration=10
	ac_end

	.balign 4, 0
