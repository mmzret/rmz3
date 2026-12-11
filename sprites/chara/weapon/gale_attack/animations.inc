	animations gCharaAnimations_weapon_gale_attack
	.4byte .Lweapon_gale_attack_anim0
	.4byte .Lweapon_gale_attack_anim1

.Lweapon_gale_attack_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=1, duration=2
	ac_goto 2

.Lweapon_gale_attack_anim1:
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_end

	.balign 4, 0
