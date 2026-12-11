.balign 4, 0

.global gCharaGraphics_zero_stun_50
gCharaGraphics_zero_stun_50:
ZeroStun500: @ Graphic 0
	graphic BPP4, src=ZeroStun500_Tiles, size=736, tile=0, rowsize=184

ZeroStun501: @ Graphic 1
	graphic BPP4, src=ZeroStun501_Tiles, size=736, tile=0, rowsize=184

ZeroStun500_Tiles: .incbin "sprites/chara/zero/stun/50/sheet/0.4bpp"

ZeroStun501_Tiles: .incbin "sprites/chara/zero/stun/50/sheet/1.4bpp"
