	animations gCharaAnimations_hellbat_bat
	.4byte .Lhellbat_bat_anim0
	.4byte .Lhellbat_bat_anim1
	.4byte .Lhellbat_bat_anim2
	.4byte .Lhellbat_bat_anim3
	.4byte .Lhellbat_bat_anim4

.Lhellbat_bat_anim0:
	ac_frame idx=10, duration=1
	ac_frame idx=9, duration=1
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=3
	ac_end

.Lhellbat_bat_anim1:
	ac_frame idx=4, duration=3
	ac_frame idx=5, duration=3
	ac_goto 0

.Lhellbat_bat_anim2:
	ac_frame idx=6, duration=1
	ac_frame idx=7, duration=1
	ac_frame idx=8, duration=1
	ac_end

.Lhellbat_bat_anim3:
	ac_end

.Lhellbat_bat_anim4:
	ac_end

	.balign 4, 0
