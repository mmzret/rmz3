	animations gObjectAnimations_resistance_base_cat_216
	.4byte .Lresistance_base_cat_216_anim0
	.4byte .Lresistance_base_cat_216_anim1
	.4byte .Lresistance_base_cat_216_anim2
	.4byte .Lresistance_base_cat_216_anim3

.Lresistance_base_cat_216_anim0:
	ac_frame idx=1, duration=12
	ac_frame idx=0, duration=12
	ac_frame idx=1, duration=12
	ac_frame idx=2, duration=12
	ac_goto 0

.Lresistance_base_cat_216_anim1:
	ac_frame idx=4, duration=12
	ac_frame idx=3, duration=12
	ac_frame idx=4, duration=12
	ac_frame idx=5, duration=12
	ac_goto 0

.Lresistance_base_cat_216_anim2:
	ac_frame idx=6, duration=100
	ac_frame idx=8, duration=100
	ac_end

.Lresistance_base_cat_216_anim3:
	ac_frame idx=7, duration=100
	ac_frame idx=9, duration=100
	ac_end

	.balign 4, 0
