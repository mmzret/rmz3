	animations gObjectAnimations_ciel_minigame_234
	.4byte .Lciel_minigame_234_anim0
	.4byte .Lciel_minigame_234_anim1
	.4byte .Lciel_minigame_234_anim2
	.4byte .Lciel_minigame_234_anim3

.Lciel_minigame_234_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lciel_minigame_234_anim1:
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=6, duration=3
	ac_frame idx=7, duration=3
	ac_frame idx=8, duration=3
	ac_frame idx=9, duration=3
	ac_frame idx=2, duration=6
	ac_frame idx=3, duration=6
	ac_frame idx=4, duration=6
	ac_frame idx=5, duration=6
	ac_goto 8

.Lciel_minigame_234_anim2:
	ac_frame idx=11, duration=3
	ac_frame idx=12, duration=3
	ac_frame idx=13, duration=3
	ac_frame idx=14, duration=3
	ac_frame idx=10, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=10, duration=4
	ac_frame idx=0, duration=2
	ac_end

.Lciel_minigame_234_anim3:
	ac_frame idx=15, duration=4
	ac_frame idx=16, duration=4
	ac_frame idx=17, duration=4
	ac_frame idx=18, duration=4
	ac_goto 0

	.balign 4, 0
