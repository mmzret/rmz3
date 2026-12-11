	animations gObjectAnimations_phantom_makibishi
	.4byte .Lphantom_makibishi_anim0
	.4byte .Lphantom_makibishi_anim1
	.4byte .Lphantom_makibishi_anim2
	.4byte .Lphantom_makibishi_anim3

.Lphantom_makibishi_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lphantom_makibishi_anim1:
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_goto 0

.Lphantom_makibishi_anim2:
	ac_frame idx=4, duration=2
	ac_frame idx=8, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=10, duration=2
	ac_end

.Lphantom_makibishi_anim3:
	ac_frame idx=10, duration=1
	ac_end

	.balign 4, 0
