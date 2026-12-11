	animations gObjectAnimations_enemy_flopper
	.4byte .Lenemy_flopper_anim0
	.4byte .Lenemy_flopper_anim1

.Lenemy_flopper_anim0:
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=2, duration=10
	ac_frame idx=3, duration=10
	ac_goto 0

.Lenemy_flopper_anim1:
	ac_frame idx=0, duration=10
	ac_frame idx=4, duration=10
	ac_frame idx=2, duration=10
	ac_frame idx=5, duration=10
	ac_goto 0

	.balign 4, 0
