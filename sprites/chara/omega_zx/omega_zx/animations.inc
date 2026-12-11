	animations gCharaAnimations_omega_zx_omega_zx
	.4byte .Lomega_zx_omega_zx_anim0
	.4byte .Lomega_zx_omega_zx_anim1
	.4byte .Lomega_zx_omega_zx_anim2
	.4byte .Lomega_zx_omega_zx_anim3
	.4byte .Lomega_zx_omega_zx_anim4

.Lomega_zx_omega_zx_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lomega_zx_omega_zx_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Lomega_zx_omega_zx_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Lomega_zx_omega_zx_anim3:
	ac_frame idx=3, duration=3
	ac_frame idx=2, duration=3
	ac_goto 0

.Lomega_zx_omega_zx_anim4:
	ac_frame idx=4, duration=1
	ac_end

	.balign 4, 0
