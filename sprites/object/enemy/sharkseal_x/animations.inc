	animations gObjectAnimations_enemy_sharkseal_x
	.4byte .Lenemy_sharkseal_x_anim0
	.4byte .Lenemy_sharkseal_x_anim1
	.4byte .Lenemy_sharkseal_x_anim2
	.4byte .Lenemy_sharkseal_x_anim3
	.4byte .Lenemy_sharkseal_x_anim4
	.4byte .Lenemy_sharkseal_x_anim5
	.4byte .Lenemy_sharkseal_x_anim6

.Lenemy_sharkseal_x_anim0:
	ac_frame idx=0, duration=6
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=6
	ac_frame idx=3, duration=6
	ac_frame idx=4, duration=6
	ac_frame idx=5, duration=6
	ac_frame idx=6, duration=6
	ac_frame idx=7, duration=6
	ac_frame idx=8, duration=6
	ac_goto 0

.Lenemy_sharkseal_x_anim1:
	ac_frame idx=9, duration=4
	ac_end

.Lenemy_sharkseal_x_anim2:
	ac_frame idx=12, duration=1
	ac_end

.Lenemy_sharkseal_x_anim3:
	ac_frame idx=13, duration=1
	ac_end

.Lenemy_sharkseal_x_anim4:
	ac_frame idx=14, duration=1
	ac_end

.Lenemy_sharkseal_x_anim5:
	ac_frame idx=15, duration=1
	ac_end

.Lenemy_sharkseal_x_anim6:
	ac_frame idx=10, duration=4
	ac_frame idx=11, duration=4
	ac_end

	.balign 4, 0
