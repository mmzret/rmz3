	animations gObjectAnimations_volcano_geyser_platform
	.4byte .Lvolcano_geyser_platform_anim0
	.4byte .Lvolcano_geyser_platform_anim1

.Lvolcano_geyser_platform_anim0:
	ac_frame idx=0, duration=10
	ac_end

.Lvolcano_geyser_platform_anim1:
	ac_frame idx=1, duration=10
	ac_frame idx=0, duration=10
	ac_frame idx=1, duration=10
	ac_frame idx=2, duration=10
	ac_goto 0

	.balign 4, 0
