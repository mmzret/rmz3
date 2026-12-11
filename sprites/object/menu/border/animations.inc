	animations gObjectAnimations_menu_border
	.4byte .Lmenu_border_anim0
	.4byte .Lmenu_border_anim1

.Lmenu_border_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lmenu_border_anim1:
	ac_frame idx=1, duration=6
	ac_frame idx=2, duration=8
	ac_frame idx=1, duration=4
	ac_frame idx=0, duration=10
	ac_goto 0

	.balign 4, 0
