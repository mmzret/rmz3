	animations gCharaAnimations_weapon_semi_buster
	.4byte .Lweapon_semi_buster_anim0
	.4byte .Lweapon_semi_buster_anim1
	.4byte .Lweapon_semi_buster_anim2
	.4byte .Lweapon_semi_buster_anim3
	.4byte .Lweapon_semi_buster_anim4

.Lweapon_semi_buster_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lweapon_semi_buster_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Lweapon_semi_buster_anim2:
	ac_frame idx=2, duration=1
	ac_end

.Lweapon_semi_buster_anim3:
	ac_frame idx=3, duration=1
	ac_end

.Lweapon_semi_buster_anim4:
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_goto 0

	.balign 4, 0
