	animations gCharaAnimations_resistance_base_door
	.4byte .Lresistance_base_door_anim0
	.4byte .Lresistance_base_door_anim1
	.4byte .Lresistance_base_door_anim2
	.4byte .Lresistance_base_door_anim3

.Lresistance_base_door_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=8
	ac_frame idx=3, duration=4
	ac_frame idx=2, duration=16
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=6, duration=4
	ac_frame idx=5, duration=6
	ac_frame idx=7, duration=4
	ac_frame idx=8, duration=4
	ac_frame idx=9, duration=4
	ac_frame idx=10, duration=1
	ac_end

.Lresistance_base_door_anim1:
	ac_frame idx=10, duration=1
	ac_end

.Lresistance_base_door_anim2:
	ac_frame idx=9, duration=4
	ac_frame idx=8, duration=4
	ac_frame idx=7, duration=4
	ac_frame idx=5, duration=6
	ac_frame idx=6, duration=4
	ac_frame idx=5, duration=4
	ac_frame idx=4, duration=4
	ac_frame idx=3, duration=2
	ac_frame idx=3, duration=4
	ac_frame idx=2, duration=16
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_end

.Lresistance_base_door_anim3:
	ac_frame idx=1, duration=1
	ac_end

	.balign 4, 0
