	animations gObjectAnimations_ocean_childre_ship
	.4byte .Locean_childre_ship_anim0
	.4byte .Locean_childre_ship_anim1
	.4byte .Locean_childre_ship_anim2
	.4byte .Locean_childre_ship_anim3
	.4byte .Locean_childre_ship_anim4

.Locean_childre_ship_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Locean_childre_ship_anim1:
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=6, duration=32
	ac_frame idx=10, duration=4
	ac_frame idx=8, duration=4
	ac_frame idx=9, duration=4
	ac_frame idx=3, duration=1
	ac_end

.Locean_childre_ship_anim2:
	ac_frame idx=3, duration=39
	ac_end

.Locean_childre_ship_anim3:
	ac_frame idx=9, duration=4
	ac_frame idx=8, duration=4
	ac_frame idx=10, duration=4
	ac_frame idx=6, duration=32
	ac_frame idx=5, duration=4
	ac_frame idx=4, duration=16
	ac_frame idx=11, duration=2
	ac_frame idx=0, duration=1
	ac_end

.Locean_childre_ship_anim4:
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=0, duration=10
	ac_frame idx=2, duration=10
	ac_goto 0

	.balign 4, 0
