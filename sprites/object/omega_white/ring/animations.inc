	animations gObjectAnimations_omega_white_ring
	.4byte .Lomega_white_ring_anim0
	.4byte .Lomega_white_ring_anim1
	.4byte .Lomega_white_ring_anim2
	.4byte .Lomega_white_ring_anim3
	.4byte .Lomega_white_ring_anim4
	.4byte .Lomega_white_ring_anim5
	.4byte .Lomega_white_ring_anim6
	.4byte .Lomega_white_ring_anim7
	.4byte .Lomega_white_ring_anim8
	.4byte .Lomega_white_ring_anim9

.Lomega_white_ring_anim0:
	ac_frame idx=7, duration=3
	ac_frame idx=6, duration=5
	ac_frame idx=6, duration=1
	ac_goto 2

.Lomega_white_ring_anim1:
	ac_frame idx=7, duration=2
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_frame idx=2, duration=1
	ac_end

.Lomega_white_ring_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Lomega_white_ring_anim3:
	ac_frame idx=7, duration=3
	ac_frame idx=6, duration=5
	ac_frame idx=6, duration=1
	ac_goto 2

.Lomega_white_ring_anim4:
	ac_frame idx=7, duration=2
	ac_frame idx=3, duration=3
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=1
	ac_end

.Lomega_white_ring_anim5:
	ac_frame idx=5, duration=1
	ac_end

.Lomega_white_ring_anim6:
	ac_frame idx=7, duration=8
	ac_frame idx=6, duration=1
	ac_goto 1

.Lomega_white_ring_anim7:
	ac_frame idx=7, duration=1
	ac_frame idx=6, duration=1
	ac_goto 0

.Lomega_white_ring_anim8:
	ac_frame idx=8, duration=1
	ac_end

.Lomega_white_ring_anim9:
	ac_frame idx=9, duration=1
	ac_end

	.balign 4, 0
