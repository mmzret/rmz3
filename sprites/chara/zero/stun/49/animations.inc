	animations gCharaAnimations_zero_stun_49
	.4byte .Lzero_stun_49_anim0
	.4byte .Lzero_stun_49_anim1
	.4byte .Lzero_stun_49_anim2

.Lzero_stun_49_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=6
	ac_end

.Lzero_stun_49_anim1:
	ac_frame idx=3, duration=1
	ac_goto 0

.Lzero_stun_49_anim2:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=4
	ac_frame idx=1, duration=6
	ac_end

	.balign 4, 0
