	animations gCharaAnimations_weapon_soul_launchar_flame
	.4byte .Lweapon_soul_launchar_flame_anim0
	.4byte .Lweapon_soul_launchar_flame_anim1
	.4byte .Lweapon_soul_launchar_flame_anim2
	.4byte .Lweapon_soul_launchar_flame_anim3

.Lweapon_soul_launchar_flame_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=3, duration=2
	ac_goto 0

.Lweapon_soul_launchar_flame_anim1:
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=7, duration=4
	ac_goto 0

.Lweapon_soul_launchar_flame_anim2:
	ac_frame idx=6, duration=2
	ac_frame idx=1, duration=4
	ac_frame idx=0, duration=4
	ac_end

.Lweapon_soul_launchar_flame_anim3:
	ac_frame idx=8, duration=2
	ac_frame idx=10, duration=2
	ac_frame idx=9, duration=2
	ac_frame idx=11, duration=2
	ac_goto 0

	.balign 4, 0
