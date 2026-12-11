	animations gCharaAnimations_weapon_lemon
	.4byte .Lweapon_lemon_anim0
	.4byte .Lweapon_lemon_anim1
	.4byte .Lweapon_lemon_anim2

.Lweapon_lemon_anim0:
	ac_frame idx=0, duration=3
	ac_frame idx=1, duration=3
	ac_goto 0

.Lweapon_lemon_anim1:
	ac_frame idx=2, duration=3
	ac_frame idx=3, duration=3
	ac_goto 0

.Lweapon_lemon_anim2:
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_goto 0

	.balign 4, 0
