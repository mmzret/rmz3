	animations gObjectAnimations_volcano_geyser
	.4byte .Lvolcano_geyser_anim0
	.4byte .Lvolcano_geyser_anim1
	.4byte .Lvolcano_geyser_anim2
	.4byte .Lvolcano_geyser_anim3
	.4byte .Lvolcano_geyser_anim4
	.4byte .Lvolcano_geyser_anim5
	.4byte .Lvolcano_geyser_anim6

.Lvolcano_geyser_anim0:
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=2, duration=10
	ac_frame idx=3, duration=10
	ac_goto 0

.Lvolcano_geyser_anim1:
	ac_frame idx=4, duration=1
	ac_end

.Lvolcano_geyser_anim2:
	ac_frame idx=5, duration=1
	ac_end

.Lvolcano_geyser_anim3:
	ac_frame idx=6, duration=1
	ac_end

.Lvolcano_geyser_anim4:
	ac_frame idx=7, duration=1
	ac_end

.Lvolcano_geyser_anim5:
	ac_frame idx=8, duration=1
	ac_end

.Lvolcano_geyser_anim6:
	ac_frame idx=9, duration=1
	ac_end

	.balign 4, 0
