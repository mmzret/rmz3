	animations gObjectAnimations_childre_ear_shot
	.4byte .Lchildre_ear_shot_anim0
	.4byte .Lchildre_ear_shot_anim1
	.4byte .Lchildre_ear_shot_anim2
	.4byte .Lchildre_ear_shot_anim3
	.4byte .Lchildre_ear_shot_anim4
	.4byte .Lchildre_ear_shot_anim5

.Lchildre_ear_shot_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_goto 0

.Lchildre_ear_shot_anim1:
	ac_frame idx=3, duration=2
	ac_frame idx=4, duration=2
	ac_frame idx=5, duration=2
	ac_goto 0

.Lchildre_ear_shot_anim2:
	ac_frame idx=6, duration=1
	ac_end

.Lchildre_ear_shot_anim3:
	ac_frame idx=7, duration=1
	ac_end

.Lchildre_ear_shot_anim4:
	ac_frame idx=8, duration=1
	ac_end

.Lchildre_ear_shot_anim5:
	ac_frame idx=9, duration=1
	ac_end

	.balign 4, 0
