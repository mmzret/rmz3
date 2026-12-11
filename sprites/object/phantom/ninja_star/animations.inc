	animations gObjectAnimations_phantom_ninja_star
	.4byte .Lphantom_ninja_star_anim0
	.4byte .Lphantom_ninja_star_anim1
	.4byte .Lphantom_ninja_star_anim2
	.4byte .Lphantom_ninja_star_anim3
	.4byte .Lphantom_ninja_star_anim4
	.4byte .Lphantom_ninja_star_anim5

.Lphantom_ninja_star_anim0:
	ac_frame idx=0, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_goto 0

.Lphantom_ninja_star_anim1:
	ac_frame idx=3, duration=1
	ac_end

.Lphantom_ninja_star_anim2:
	ac_frame idx=4, duration=1
	ac_end

.Lphantom_ninja_star_anim3:
	ac_frame idx=5, duration=12
	ac_frame idx=6, duration=6
	ac_frame idx=7, duration=6
	ac_frame idx=8, duration=6
	ac_end

.Lphantom_ninja_star_anim4:
	ac_frame idx=9, duration=3
	ac_frame idx=10, duration=3
	ac_frame idx=11, duration=3
	ac_goto 0

.Lphantom_ninja_star_anim5:
	ac_frame idx=12, duration=1
	ac_end

	.balign 4, 0
