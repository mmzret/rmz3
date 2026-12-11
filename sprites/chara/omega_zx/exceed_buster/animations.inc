	animations gCharaAnimations_omega_zx_exceed_buster
	.4byte .Lomega_zx_exceed_buster_anim0
	.4byte .Lomega_zx_exceed_buster_anim1

.Lomega_zx_exceed_buster_anim0:
	ac_frame idx=3, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_goto 4

.Lomega_zx_exceed_buster_anim1:
	ac_frame idx=3, duration=1
	ac_end

	.balign 4, 0
