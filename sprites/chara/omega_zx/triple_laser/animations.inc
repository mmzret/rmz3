	animations gCharaAnimations_omega_zx_triple_laser
	.4byte .Lomega_zx_triple_laser_anim0
	.4byte .Lomega_zx_triple_laser_anim1
	.4byte .Lomega_zx_triple_laser_anim2
	.4byte .Lomega_zx_triple_laser_anim3
	.4byte .Lomega_zx_triple_laser_anim4
	.4byte .Lomega_zx_triple_laser_anim5
	.4byte .Lomega_zx_triple_laser_anim6

.Lomega_zx_triple_laser_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_goto 0

.Lomega_zx_triple_laser_anim1:
	ac_frame idx=0, duration=1
	ac_end

.Lomega_zx_triple_laser_anim2:
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_goto 0

.Lomega_zx_triple_laser_anim3:
	ac_frame idx=3, duration=1
	ac_end

.Lomega_zx_triple_laser_anim4:
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=8, duration=2
	ac_goto 0

.Lomega_zx_triple_laser_anim5:
	ac_frame idx=6, duration=1
	ac_end

.Lomega_zx_triple_laser_anim6:
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=11, duration=2
	ac_frame idx=12, duration=2
	ac_goto 0

	.balign 4, 0
