.balign 4, 0

.global gCharaGraphics_zero_stun_49
gCharaGraphics_zero_stun_49:
ZeroStun490: @ Graphic 0
	graphic BPP4, src=ZeroStun490_Tiles, size=672, tile=0, rowsize=168

ZeroStun491: @ Graphic 1
	graphic BPP4, src=ZeroStun491_Tiles, size=672, tile=0, rowsize=168

ZeroStun492: @ Graphic 2
	graphic BPP4, src=ZeroStun492_Tiles, size=736, tile=0, rowsize=184

ZeroStun490_Tiles: .incbin "sprites/chara/zero/stun/49/sheet/0.4bpp"

ZeroStun491_Tiles: .incbin "sprites/chara/zero/stun/49/sheet/1.4bpp"

ZeroStun492_Tiles: .incbin "sprites/chara/zero/stun/49/sheet/2.4bpp"
