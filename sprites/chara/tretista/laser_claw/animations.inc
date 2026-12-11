	animations gCharaAnimations_tretista_laser_claw
	.4byte .Ltretista_laser_claw_anim0
	.4byte .Ltretista_laser_claw_anim1
	.4byte .Ltretista_laser_claw_anim2

.Ltretista_laser_claw_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_goto 0

.Ltretista_laser_claw_anim1:
	ac_frame idx=6, duration=1
	ac_end

.Ltretista_laser_claw_anim2:
	ac_frame idx=7, duration=1
	ac_end

	.balign 4, 0
