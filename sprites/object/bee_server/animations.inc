	animations gObjectAnimations_bee_server
	.4byte .Lbee_server_anim0
	.4byte .Lbee_server_anim1
	.4byte .Lbee_server_anim2
	.4byte .Lbee_server_anim3
	.4byte .Lbee_server_anim4
	.4byte .Lbee_server_anim5
	.4byte .Lbee_server_anim6
	.4byte .Lbee_server_anim7
	.4byte .Lbee_server_anim8

.Lbee_server_anim0:
	ac_frame idx=0, duration=1
	ac_end

.Lbee_server_anim1:
	ac_frame idx=1, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=4, duration=4
	ac_frame idx=5, duration=1
	ac_end

.Lbee_server_anim2:
	ac_frame idx=6, duration=6
	ac_frame idx=7, duration=6
	ac_frame idx=8, duration=6
	ac_frame idx=9, duration=6
	ac_goto 0

.Lbee_server_anim3:
	ac_frame idx=4, duration=4
	ac_frame idx=3, duration=4
	ac_frame idx=2, duration=4
	ac_frame idx=1, duration=4
	ac_frame idx=0, duration=1
	ac_end

.Lbee_server_anim4:
	ac_frame idx=12, duration=6
	ac_frame idx=10, duration=6
	ac_frame idx=11, duration=6
	ac_frame idx=10, duration=6
	ac_goto 0

.Lbee_server_anim5:
	ac_frame idx=13, duration=6
	ac_frame idx=14, duration=6
	ac_frame idx=15, duration=6
	ac_frame idx=16, duration=6
	ac_frame idx=17, duration=6
	ac_frame idx=18, duration=6
	ac_goto 2

.Lbee_server_anim6:
	ac_frame idx=19, duration=6
	ac_frame idx=20, duration=6
	ac_frame idx=21, duration=6
	ac_frame idx=22, duration=6
	ac_end

.Lbee_server_anim7:
	ac_frame idx=23, duration=4
	ac_frame idx=24, duration=4
	ac_frame idx=25, duration=4
	ac_frame idx=26, duration=4
	ac_end

.Lbee_server_anim8:
	ac_frame idx=28, duration=6
	ac_frame idx=27, duration=6
	ac_frame idx=29, duration=6
	ac_frame idx=27, duration=6
	ac_goto 0

	.balign 4, 0
