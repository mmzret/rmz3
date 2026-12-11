	animations gObjectAnimations_spark
	.4byte .Lspark_anim0
	.4byte .Lspark_anim1
	.4byte .Lspark_anim2
	.4byte .Lspark_anim3

.Lspark_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lspark_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Lspark_anim2:
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=4, duration=4
	ac_goto 0

.Lspark_anim3:
	ac_frame idx=5, duration=1
	ac_end

	.balign 4, 0
