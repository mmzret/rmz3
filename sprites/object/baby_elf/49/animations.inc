	animations gObjectAnimations_baby_elf_49
	.4byte .Lbaby_elf_49_anim0
	.4byte .Lbaby_elf_49_anim1
	.4byte .Lbaby_elf_49_anim2

.Lbaby_elf_49_anim0:
	ac_frame idx=0, duration=2
	ac_frame idx=1, duration=2
	ac_frame idx=2, duration=2
	ac_frame idx=3, duration=2
	ac_goto 0

.Lbaby_elf_49_anim1:
	ac_frame idx=7, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=7, duration=2
	ac_frame idx=6, duration=2
	ac_frame idx=5, duration=2
	ac_frame idx=4, duration=2
	ac_end

.Lbaby_elf_49_anim2:
	ac_frame idx=4, duration=2
	ac_frame idx=6, duration=2
	ac_goto 0

	.balign 4, 0
