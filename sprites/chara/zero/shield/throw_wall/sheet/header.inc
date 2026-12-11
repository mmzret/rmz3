.balign 4, 0

.global gCharaGraphics_zero_shield_throw_wall
gCharaGraphics_zero_shield_throw_wall:
ZeroShieldThrowWall0: @ Graphic 0
	graphic BPP4, src=ZeroShieldThrowWall0_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowWall1: @ Graphic 1
	graphic BPP4, src=ZeroShieldThrowWall1_Tiles, size=736, tile=0, rowsize=184

ZeroShieldThrowWall2: @ Graphic 2
	graphic BPP4, src=ZeroShieldThrowWall2_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowWall3: @ Graphic 3
	graphic BPP4, src=ZeroShieldThrowWall3_Tiles, size=864, tile=0, rowsize=216

ZeroShieldThrowWall4: @ Graphic 4
	graphic BPP4, src=ZeroShieldThrowWall4_Tiles, size=992, tile=0, rowsize=248

ZeroShieldThrowWall5: @ Graphic 5
	graphic BPP4, src=ZeroShieldThrowWall5_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowWall6: @ Graphic 6
	graphic BPP4, src=ZeroShieldThrowWall6_Tiles, size=768, tile=0, rowsize=192

ZeroShieldThrowWall0_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/0.4bpp"

ZeroShieldThrowWall1_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/1.4bpp"

ZeroShieldThrowWall2_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/2.4bpp"

ZeroShieldThrowWall3_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/3.4bpp"

ZeroShieldThrowWall4_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/4.4bpp"

ZeroShieldThrowWall5_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/5.4bpp"

ZeroShieldThrowWall6_Tiles: .incbin "sprites/chara/zero/shield/throw_wall/sheet/6.4bpp"
