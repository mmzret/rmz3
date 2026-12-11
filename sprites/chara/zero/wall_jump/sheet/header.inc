.balign 4, 0

.global gCharaGraphics_zero_wall_jump
gCharaGraphics_zero_wall_jump:
ZeroWallJump0: @ Graphic 0
	graphic BPP4, src=ZeroWallJump0_Tiles, size=672, tile=0, rowsize=168

ZeroWallJump1: @ Graphic 1
	graphic BPP4, src=ZeroWallJump1_Tiles, size=768, tile=0, rowsize=192

ZeroWallJump2: @ Graphic 2
	graphic BPP4, src=ZeroWallJump2_Tiles, size=576, tile=0, rowsize=144

ZeroWallJump3: @ Graphic 3
	graphic BPP4, src=ZeroWallJump3_Tiles, size=576, tile=0, rowsize=144

ZeroWallJump4: @ Graphic 4
	graphic BPP4, src=ZeroWallJump4_Tiles, size=1024, tile=0, rowsize=256

ZeroWallJump5: @ Graphic 5
	graphic BPP4, src=ZeroWallJump5_Tiles, size=576, tile=0, rowsize=144

ZeroWallJump0_Tiles: .incbin "sprites/chara/zero/wall_jump/sheet/0.4bpp"

ZeroWallJump1_Tiles: .incbin "sprites/chara/zero/wall_jump/sheet/1.4bpp"

ZeroWallJump2_Tiles: .incbin "sprites/chara/zero/wall_jump/sheet/2.4bpp"

ZeroWallJump3_Tiles: .incbin "sprites/chara/zero/wall_jump/sheet/3.4bpp"

ZeroWallJump4_Tiles: .incbin "sprites/chara/zero/wall_jump/sheet/4.4bpp"

ZeroWallJump5_Tiles: .incbin "sprites/chara/zero/wall_jump/sheet/5.4bpp"
