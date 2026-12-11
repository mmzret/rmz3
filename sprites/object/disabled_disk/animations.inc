	animations gObjectAnimations_disabled_disk
	.4byte .Ldisabled_disk_anim0
	.4byte .Ldisabled_disk_anim1
	.4byte .Ldisabled_disk_anim2

.Ldisabled_disk_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Ldisabled_disk_anim1:
	ac_frame idx=1, duration=1
	ac_end

.Ldisabled_disk_anim2:
	ac_frame idx=2, duration=1
	ac_end

	.balign 4, 0
