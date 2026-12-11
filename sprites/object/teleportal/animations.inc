	animations gObjectAnimations_teleportal
	.4byte .Lteleportal_anim0
	.4byte .Lteleportal_anim1
	.4byte .Lteleportal_anim2
	.4byte .Lteleportal_anim3

.Lteleportal_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lteleportal_anim1:
	ac_frame idx=20, duration=6
	ac_frame idx=21, duration=16
	ac_frame idx=20, duration=6
	ac_frame idx=0, duration=10
	ac_goto 0

.Lteleportal_anim2:
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=4
	ac_frame idx=0, duration=2
	ac_frame idx=19, duration=2
	ac_frame idx=18, duration=2
	ac_frame idx=17, duration=2
	ac_frame idx=16, duration=2
	ac_frame idx=15, duration=2
	ac_frame idx=14, duration=2
	ac_frame idx=13, duration=2
	ac_frame idx=12, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_goto 12

.Lteleportal_anim3:
	ac_frame idx=8, duration=2
	ac_frame idx=10, duration=4
	ac_frame idx=9, duration=4
	ac_frame idx=11, duration=2
	ac_frame idx=0, duration=2
	ac_end

	.balign 4, 0
