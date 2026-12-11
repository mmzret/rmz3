	animations gCharaAnimations_cyberelf_animal
	.4byte .Lcyberelf_animal_anim0
	.4byte .Lcyberelf_animal_anim1

.Lcyberelf_animal_anim0:
	ac_frame idx=0, duration=5
	ac_frame idx=1, duration=5
	ac_frame idx=2, duration=5
	ac_frame idx=3, duration=5
	ac_goto 0

.Lcyberelf_animal_anim1:
	ac_frame idx=4, duration=5
	ac_frame idx=5, duration=5
	ac_frame idx=6, duration=5
	ac_frame idx=7, duration=5
	ac_goto 0

	.balign 4, 0
