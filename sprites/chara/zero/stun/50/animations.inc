	animations gCharaAnimations_zero_stun_50
	.4byte .Lzero_stun_50_anim0
	.4byte .Lzero_stun_50_anim1
	.4byte .Lzero_stun_50_anim2

.Lzero_stun_50_anim0:
	ac_frame idx=3, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=6
	ac_end

.Lzero_stun_50_anim1:
	ac_frame idx=0, duration=1
	ac_end

.Lzero_stun_50_anim2:
	ac_frame idx=3, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=3, duration=2
	ac_frame idx=0, duration=4
	ac_frame idx=0, duration=6
	ac_end

	.balign 4, 0
