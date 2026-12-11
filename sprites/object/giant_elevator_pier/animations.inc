	animations gObjectAnimations_giant_elevator_pier
	.4byte .Lgiant_elevator_pier_anim0
	.4byte .Lgiant_elevator_pier_anim1

.Lgiant_elevator_pier_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lgiant_elevator_pier_anim1:
	ac_frame idx=2, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=0, duration=16
	ac_goto 0

	.balign 4, 0
