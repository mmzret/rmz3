	animations gCharaAnimations_weapon_split_heaven
	.4byte .Lweapon_split_heaven_anim0
	.4byte .Lweapon_split_heaven_anim1
	.4byte .Lweapon_split_heaven_anim2
	.4byte .Lweapon_split_heaven_anim3
	.4byte .Lweapon_split_heaven_anim4
	.4byte .Lweapon_split_heaven_anim5

.Lweapon_split_heaven_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=4
	ac_end

.Lweapon_split_heaven_anim1:
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_goto 3

.Lweapon_split_heaven_anim2:
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_end

.Lweapon_split_heaven_anim3:
	ac_frame idx=8, duration=2
	ac_frame idx=9, duration=4
	ac_end

.Lweapon_split_heaven_anim4:
	ac_frame idx=10, duration=2
	ac_frame idx=11, duration=2
	ac_frame idx=12, duration=2
	ac_frame idx=13, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=16, duration=2
	ac_goto 6

.Lweapon_split_heaven_anim5:
	ac_frame idx=17, duration=2
	ac_frame idx=18, duration=2
	ac_end

	.balign 4, 0
