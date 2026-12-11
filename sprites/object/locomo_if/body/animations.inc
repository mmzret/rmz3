	animations gObjectAnimations_locomo_if_body
	.4byte .Llocomo_if_body_anim0
	.4byte .Llocomo_if_body_anim1
	.4byte .Llocomo_if_body_anim2
	.4byte .Llocomo_if_body_anim3
	.4byte .Llocomo_if_body_anim4
	.4byte .Llocomo_if_body_anim5
	.4byte .Llocomo_if_body_anim6
	.4byte .Llocomo_if_body_anim7
	.4byte .Llocomo_if_body_anim8
	.4byte .Llocomo_if_body_anim9
	.4byte .Llocomo_if_body_anim10
	.4byte .Llocomo_if_body_anim11
	.4byte .Llocomo_if_body_anim12

.Llocomo_if_body_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Llocomo_if_body_anim1:
	ac_frame idx=0, duration=6
	ac_frame idx=1, duration=6
	ac_end

.Llocomo_if_body_anim2:
	ac_frame idx=1, duration=6
	ac_frame idx=0, duration=6
	ac_end

.Llocomo_if_body_anim3:
	ac_frame idx=0, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=3, duration=6
	ac_end

.Llocomo_if_body_anim4:
	ac_frame idx=3, duration=1
	ac_end

.Llocomo_if_body_anim5:
	ac_frame idx=3, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=0, duration=6
	ac_end

.Llocomo_if_body_anim6:
	ac_frame idx=3, duration=5
	ac_frame idx=4, duration=5
	ac_goto 0

.Llocomo_if_body_anim7:
	ac_frame idx=3, duration=5
	ac_frame idx=5, duration=5
	ac_goto 0

.Llocomo_if_body_anim8:
	ac_frame idx=6, duration=1
	ac_end

.Llocomo_if_body_anim9:
	ac_frame idx=7, duration=1
	ac_end

.Llocomo_if_body_anim10:
	ac_frame idx=8, duration=1
	ac_end

.Llocomo_if_body_anim11:
	ac_frame idx=9, duration=1
	ac_end

.Llocomo_if_body_anim12:
	ac_frame idx=10, duration=1
	ac_end

	.balign 4, 0
