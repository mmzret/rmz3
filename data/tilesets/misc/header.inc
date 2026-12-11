.section .rodata
.balign 4, 0

@ タイルアニメーションで使う小さいタイルデータ (例えば、火山でドリルのように回転しているトゲは、元のタイルセットにもあるが、アニメーション時にはここにあるもので同じところを置き換えることでアニメーションさせる)
@ パレットと(パレットIDを指定する)タイルマップは、タイルセットのものを使う

.global gTilesetAnims
gTilesetAnims:

@ lava animation (part1)

MiscTileset0: @ 0x087D5A2C
	graphic NO_PAL|BPP4, src=MiscTileset0_Tiles, size=576, tile=302, rowsize=144
	palette src=MiscTileset0_Pal, size=0, dst=0

MiscTileset1: @ 0x087D5A40
	graphic NO_PAL|BPP4, src=MiscTileset1_Tiles, size=576, tile=302, rowsize=144
	palette src=MiscTileset1_Pal, size=0, dst=0

MiscTileset2: @ 0x087D5A54
	graphic NO_PAL|BPP4, src=MiscTileset2_Tiles, size=576, tile=302, rowsize=144
	palette src=MiscTileset2_Pal, size=0, dst=0

MiscTileset3: @ 0x087D5A68
	graphic NO_PAL|BPP4, src=MiscTileset3_Tiles, size=576, tile=302, rowsize=144
	palette src=MiscTileset3_Pal, size=0, dst=0

MiscTileset4: @ 0x087D5A7C
	graphic NO_PAL|BPP4, src=MiscTileset4_Tiles, size=576, tile=302, rowsize=144
	palette src=MiscTileset4_Pal, size=0, dst=0

@ screw spike (part1) in volcano

MiscTileset5: @ 0x087D5A90
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset5_Tiles, size=192, tile=605, rowsize=96
	palette src=MiscTileset5_Pal, size=0, dst=0

MiscTileset6: @ 0x087D5AA4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset6_Tiles, size=192, tile=605, rowsize=96
	palette src=MiscTileset6_Pal, size=0, dst=0

MiscTileset7: @ 0x087D5AB8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset7_Tiles, size=192, tile=605, rowsize=96
	palette src=MiscTileset7_Pal, size=0, dst=0

MiscTileset8: @ 0x087D5ACC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset8_Tiles, size=192, tile=605, rowsize=96
	palette src=MiscTileset8_Pal, size=0, dst=0

@ アグニス火山の基地で、リコイルロッドで動かせる棺桶のようなコンテナ付近の背景にある、ガラス越しに見えるマグマのアニメーション (tileset: VolcanoTileset4)

MiscTileset9: @ 0x087D5AE0
	graphic NO_PAL|BPP4, src=MiscTileset9_Tiles, size=384, tile=754, rowsize=96
	palette src=MiscTileset9_Pal, size=0, dst=0

MiscTileset10: @ 0x087D5AF4
	graphic NO_PAL|BPP4, src=MiscTileset10_Tiles, size=384, tile=754, rowsize=96
	palette src=MiscTileset10_Pal, size=0, dst=0

MiscTileset11: @ 0x087D5B08
	graphic NO_PAL|BPP4, src=MiscTileset11_Tiles, size=384, tile=754, rowsize=96
	palette src=MiscTileset11_Pal, size=0, dst=0

MiscTileset12: @ 0x087D5B1C
	graphic NO_PAL|BPP4, src=MiscTileset12_Tiles, size=384, tile=754, rowsize=96
	palette src=MiscTileset12_Pal, size=0, dst=0

MiscTileset13: @ 0x087D5B30
	graphic NO_PAL|BPP4, src=MiscTileset13_Tiles, size=384, tile=754, rowsize=96
	palette src=MiscTileset13_Pal, size=0, dst=0

@ screw spike (part2) in volcano

MiscTileset14: @ 0x087D5B44
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset14_Tiles, size=192, tile=624, rowsize=96
	palette src=MiscTileset14_Pal, size=0, dst=0

MiscTileset15: @ 0x087D5B58
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset15_Tiles, size=192, tile=624, rowsize=96
	palette src=MiscTileset15_Pal, size=0, dst=0

MiscTileset16: @ 0x087D5B6C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset16_Tiles, size=192, tile=624, rowsize=96
	palette src=MiscTileset16_Pal, size=0, dst=0

MiscTileset17: @ 0x087D5B80
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset17_Tiles, size=192, tile=624, rowsize=96
	palette src=MiscTileset17_Pal, size=0, dst=0

@ eruption in volcano

MiscTileset18: @ 0x087D5B94
	graphic NO_PAL|BPP4, src=MiscTileset18_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset18_Pal, size=0, dst=0

MiscTileset19: @ 0x087D5BA8
	graphic NO_PAL|BPP4, src=MiscTileset19_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset19_Pal, size=0, dst=0

MiscTileset20: @ 0x087D5BBC
	graphic NO_PAL|BPP4, src=MiscTileset20_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset20_Pal, size=0, dst=0

MiscTileset21: @ 0x087D5BD0
	graphic NO_PAL|BPP4, src=MiscTileset21_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset21_Pal, size=0, dst=0

MiscTileset22: @ 0x087D5BE4
	graphic NO_PAL|BPP4, src=MiscTileset22_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset22_Pal, size=0, dst=0

MiscTileset23: @ 0x087D5BF8
	graphic NO_PAL|BPP4, src=MiscTileset23_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset23_Pal, size=0, dst=0

MiscTileset24: @ 0x087D5C0C
	graphic NO_PAL|BPP4, src=MiscTileset24_Tiles, size=1024, tile=704, rowsize=256
	palette src=MiscTileset24_Pal, size=0, dst=0

@ lava river?

MiscTileset25: @ 0x087D5C20
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset25_Tiles, size=2048, tile=32, rowsize=512
	palette src=MiscTileset25_Pal, size=0, dst=0

MiscTileset26: @ 0x087D5C34
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset26_Tiles, size=2048, tile=32, rowsize=512
	palette src=MiscTileset26_Pal, size=0, dst=0

MiscTileset27: @ 0x087D5C48
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset27_Tiles, size=2048, tile=32, rowsize=512
	palette src=MiscTileset27_Pal, size=0, dst=0

MiscTileset28: @ 0x087D5C5C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset28_Tiles, size=2048, tile=32, rowsize=512
	palette src=MiscTileset28_Pal, size=0, dst=0

@ dummy? (data is 0 bytes)

MiscTileset29: @ 0x087D5C70
	graphic NO_PAL, src=MiscTileset33_Tiles, size=0, tile=32, rowsize=0
	palette src=MiscTileset28_Pal, size=0, dst=0

MiscTileset30: @ 0x087D5C84
	graphic NO_PAL, src=MiscTileset33_Tiles, size=0, tile=32, rowsize=0
	palette src=MiscTileset28_Pal, size=0, dst=0

MiscTileset31: @ 0x087D5C98
	graphic NO_PAL, src=MiscTileset33_Tiles, size=0, tile=32, rowsize=0
	palette src=MiscTileset28_Pal, size=0, dst=0

MiscTileset32: @ 0x087D5CAC
	graphic NO_PAL, src=MiscTileset33_Tiles, size=0, tile=32, rowsize=0
	palette src=MiscTileset28_Pal, size=0, dst=0


MiscTileset33: @ 0x087D5CC0
	graphic NO_PAL|BPP4, src=MiscTileset33_Tiles, size=256, tile=171, rowsize=64
	palette src=MiscTileset33_Pal, size=0, dst=0

MiscTileset34: @ 0x087D5CD4
	graphic NO_PAL|BPP4, src=MiscTileset34_Tiles, size=256, tile=171, rowsize=64
	palette src=MiscTileset34_Pal, size=0, dst=0

MiscTileset35: @ 0x087D5CE8
	graphic NO_PAL|BPP4, src=MiscTileset35_Tiles, size=256, tile=171, rowsize=64
	palette src=MiscTileset35_Pal, size=0, dst=0

MiscTileset36: @ 0x087D5CFC
	graphic NO_PAL|BPP4, src=MiscTileset36_Tiles, size=256, tile=171, rowsize=64
	palette src=MiscTileset36_Pal, size=0, dst=0

@ scrap in repair factory

MiscTileset37: @ 0x087D5D10
	graphic NO_PAL|BPP4, src=MiscTileset37_Tiles, size=768, tile=457, rowsize=192
	palette src=MiscTileset37_Pal, size=0, dst=0

MiscTileset38: @ 0x087D5D24
	graphic NO_PAL|BPP4, src=MiscTileset38_Tiles, size=768, tile=457, rowsize=192
	palette src=MiscTileset38_Pal, size=0, dst=0

MiscTileset39: @ 0x087D5D38
	graphic NO_PAL|BPP4, src=MiscTileset39_Tiles, size=768, tile=457, rowsize=192
	palette src=MiscTileset39_Pal, size=0, dst=0

MiscTileset40: @ 0x087D5D4C
	graphic NO_PAL|BPP4, src=MiscTileset40_Tiles, size=768, tile=457, rowsize=192
	palette src=MiscTileset40_Pal, size=0, dst=0

MiscTileset41: @ 0x087D5D60
	graphic NO_PAL|BPP4, src=MiscTileset41_Tiles, size=768, tile=457, rowsize=192
	palette src=MiscTileset41_Pal, size=0, dst=0

@ mushroom (large shiitake)

MiscTileset42: @ 0x087D5D74
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset42_Tiles, size=512, tile=66, rowsize=128
	palette src=MiscTileset42_Pal, size=0, dst=0

MiscTileset43: @ 0x087D5D88
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset43_Tiles, size=512, tile=66, rowsize=128
	palette src=MiscTileset43_Pal, size=0, dst=0

MiscTileset44: @ 0x087D5D9C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset44_Tiles, size=512, tile=66, rowsize=128
	palette src=MiscTileset44_Pal, size=0, dst=0

MiscTileset45: @ 0x087D5DB0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset45_Tiles, size=512, tile=66, rowsize=128
	palette src=MiscTileset45_Pal, size=0, dst=0

MiscTileset46: @ 0x087D5DC4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset46_Tiles, size=512, tile=66, rowsize=128
	palette src=MiscTileset46_Pal, size=0, dst=0

@ mushroom (enoki)

MiscTileset47: @ 0x087D5DD8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset47_Tiles, size=256, tile=64, rowsize=64
	palette src=MiscTileset47_Pal, size=0, dst=0

MiscTileset48: @ 0x087D5DEC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset48_Tiles, size=256, tile=64, rowsize=64
	palette src=MiscTileset48_Pal, size=0, dst=0

MiscTileset49: @ 0x087D5E00
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset49_Tiles, size=256, tile=64, rowsize=64
	palette src=MiscTileset49_Pal, size=0, dst=0

MiscTileset50: @ 0x087D5E14
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset50_Tiles, size=256, tile=64, rowsize=64
	palette src=MiscTileset50_Pal, size=0, dst=0

@ mushroom (small shiitake)

MiscTileset51: @ 0x087D5E28
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset51_Tiles, size=128, tile=196, rowsize=64
	palette src=MiscTileset51_Pal, size=0, dst=0

MiscTileset52: @ 0x087D5E3C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset52_Tiles, size=128, tile=196, rowsize=64
	palette src=MiscTileset52_Pal, size=0, dst=0

MiscTileset53: @ 0x087D5E50
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset53_Tiles, size=128, tile=196, rowsize=64
	palette src=MiscTileset53_Pal, size=0, dst=0

MiscTileset54: @ 0x087D5E64
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset54_Tiles, size=128, tile=196, rowsize=64
	palette src=MiscTileset54_Pal, size=0, dst=0

MiscTileset55: @ 0x087D5E78
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset55_Tiles, size=128, tile=196, rowsize=64
	palette src=MiscTileset55_Pal, size=0, dst=0

@ wood? anim in old residential

MiscTileset56: @ 0x087D5E8C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset56_Tiles, size=384, tile=320, rowsize=64
	palette src=MiscTileset56_Pal, size=0, dst=0

MiscTileset57: @ 0x087D5EA0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset57_Tiles, size=384, tile=320, rowsize=64
	palette src=MiscTileset57_Pal, size=0, dst=0

@ ベースの司令室真ん中でふわふわしてる謎の玉みたいなやつ

MiscTileset58: @ 0x087D5EB4
	graphic NO_PAL|BPP4, src=MiscTileset58_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset58_Pal, size=0, dst=0

MiscTileset59: @ 0x087D5EC8
	graphic NO_PAL|BPP4, src=MiscTileset59_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset59_Pal, size=0, dst=0

MiscTileset60: @ 0x087D5EDC
	graphic NO_PAL|BPP4, src=MiscTileset60_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset60_Pal, size=0, dst=0

MiscTileset61: @ 0x087D5EF0
	graphic NO_PAL|BPP4, src=MiscTileset61_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset61_Pal, size=0, dst=0

MiscTileset62: @ 0x087D5F04
	graphic NO_PAL|BPP4, src=MiscTileset62_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset62_Pal, size=0, dst=0

MiscTileset63: @ 0x087D5F18
	graphic NO_PAL|BPP4, src=MiscTileset63_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset63_Pal, size=0, dst=0

MiscTileset64: @ 0x087D5F2C
	graphic NO_PAL|BPP4, src=MiscTileset64_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset64_Pal, size=0, dst=0

MiscTileset65: @ 0x087D5F40
	graphic NO_PAL|BPP4, src=MiscTileset65_Tiles, size=576, tile=192, rowsize=144
	palette src=MiscTileset65_Pal, size=0, dst=0

@ 氷の前線基地の終盤にある、パイプラインの結合部みたいなところ

MiscTileset66: @ 0x087D5F54
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset66_Tiles, size=512, tile=532, rowsize=64
	palette src=MiscTileset66_Pal, size=0, dst=0

MiscTileset67: @ 0x087D5F68
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset67_Tiles, size=512, tile=532, rowsize=64
	palette src=MiscTileset67_Pal, size=0, dst=0

MiscTileset68: @ 0x087D5F7C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset68_Tiles, size=512, tile=532, rowsize=64
	palette src=MiscTileset68_Pal, size=0, dst=0

MiscTileset69: @ 0x087D5F90
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset69_Tiles, size=512, tile=532, rowsize=64
	palette src=MiscTileset69_Pal, size=0, dst=0

MiscTileset70: @ 0x087D5FA4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset70_Tiles, size=512, tile=532, rowsize=64
	palette src=MiscTileset70_Pal, size=0, dst=0

MiscTileset71: @ 0x087D5FB8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset71_Tiles, size=512, tile=532, rowsize=64
	palette src=MiscTileset71_Pal, size=0, dst=0

@ 水没した図書館の切断された電線

MiscTileset72: @ 0x087D5FCC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset72_Tiles, size=512, tile=320, rowsize=128
	palette src=MiscTileset72_Pal, size=0, dst=0

MiscTileset73: @ 0x087D5FE0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset73_Tiles, size=512, tile=320, rowsize=128
	palette src=MiscTileset73_Pal, size=0, dst=0

MiscTileset74: @ 0x087D5FF4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset74_Tiles, size=512, tile=320, rowsize=128
	palette src=MiscTileset74_Pal, size=0, dst=0

MiscTileset75: @ 0x087D6008
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset75_Tiles, size=512, tile=320, rowsize=128
	palette src=MiscTileset75_Pal, size=0, dst=0

MiscTileset76: @ 0x087D601C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset76_Tiles, size=512, tile=320, rowsize=128
	palette src=MiscTileset76_Pal, size=0, dst=0

MiscTileset77: @ 0x087D6030
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset77_Tiles, size=512, tile=320, rowsize=128
	palette src=MiscTileset77_Pal, size=0, dst=0

@ electric arc

MiscTileset78: @ 0x087D6044
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset78_Tiles, size=256, tile=334, rowsize=128
	palette src=MiscTileset78_Pal, size=0, dst=0

MiscTileset79: @ 0x087D6058
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset79_Tiles, size=256, tile=334, rowsize=128
	palette src=MiscTileset79_Pal, size=0, dst=0

MiscTileset80: @ 0x087D606C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset80_Tiles, size=256, tile=334, rowsize=128
	palette src=MiscTileset80_Pal, size=0, dst=0

MiscTileset81: @ 0x087D6080
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset81_Tiles, size=256, tile=334, rowsize=128
	palette src=MiscTileset81_Pal, size=0, dst=0

MiscTileset82: @ 0x087D6094
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset82_Tiles, size=256, tile=334, rowsize=128
	palette src=MiscTileset82_Pal, size=0, dst=0

@ Volteel Biblio "Electric Cage" (水没した図書館)

MiscTileset83: @ 0x087D60A8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset83_Tiles, size=2048, tile=64, rowsize=512
	palette src=MiscTileset83_Pal, size=0, dst=0

MiscTileset84: @ 0x087D60BC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset84_Tiles, size=2048, tile=64, rowsize=512
	palette src=MiscTileset84_Pal, size=0, dst=0

MiscTileset85: @ 0x087D60D0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset85_Tiles, size=2048, tile=64, rowsize=512
	palette src=MiscTileset85_Pal, size=0, dst=0

MiscTileset86: @ 0x087D60E4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset86_Tiles, size=2048, tile=64, rowsize=512
	palette src=MiscTileset86_Pal, size=0, dst=0

MiscTileset87: @ 0x087D60F8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset87_Tiles, size=2048, tile=64, rowsize=512
	palette src=MiscTileset87_Pal, size=0, dst=0

@ prologue snow

MiscTileset88: @ 0x087D610C
	graphic NO_PAL|BPP4, src=MiscTileset88_Tiles, size=512, tile=528, rowsize=128
	palette src=MiscTileset88_Pal, size=0, dst=0

MiscTileset89: @ 0x087D6120
	graphic NO_PAL|BPP4, src=MiscTileset89_Tiles, size=512, tile=528, rowsize=128
	palette src=MiscTileset89_Pal, size=0, dst=0

MiscTileset90: @ 0x087D6134
	graphic NO_PAL|BPP4, src=MiscTileset90_Tiles, size=512, tile=528, rowsize=128
	palette src=MiscTileset90_Pal, size=0, dst=0

MiscTileset91: @ 0x087D6148
	graphic NO_PAL|BPP4, src=MiscTileset91_Tiles, size=512, tile=528, rowsize=128
	palette src=MiscTileset91_Pal, size=0, dst=0

@ 兵器再生工場でミサイル基地クリア後のなんかのグラフィック

MiscTileset92: @ 0x087D615C
	graphic NO_PAL|BPP4, src=MiscTileset92_Tiles, size=320, tile=1013, rowsize=80
	palette src=MiscTileset92_Pal, size=0, dst=0


MiscTileset93: @ 0x087D6170
	graphic NO_PAL|BPP4, src=MiscTileset93_Tiles, size=128, tile=588, rowsize=32
	palette src=MiscTileset93_Pal, size=0, dst=0

MiscTileset94: @ 0x087D6184
	graphic NO_PAL|BPP4, src=MiscTileset94_Tiles, size=128, tile=588, rowsize=32
	palette src=MiscTileset94_Pal, size=0, dst=0

MiscTileset95: @ 0x087D6198
	graphic NO_PAL|BPP4, src=MiscTileset95_Tiles, size=128, tile=588, rowsize=32
	palette src=MiscTileset95_Pal, size=0, dst=0

MiscTileset96: @ 0x087D61AC
	graphic NO_PAL|BPP4, src=MiscTileset96_Tiles, size=128, tile=588, rowsize=32
	palette src=MiscTileset96_Pal, size=0, dst=0

MiscTileset97: @ 0x087D61C0
	graphic NO_PAL|BPP4, src=MiscTileset97_Tiles, size=128, tile=588, rowsize=32
	palette src=MiscTileset97_Pal, size=0, dst=0

@ エネルギー施設のボス部屋の真ん中にあるクリスタル(コピーされたダークエルフ?) (tileset: PlantTileset1)

MiscTileset98: @ 0x087D61D4
	graphic NO_PAL|BPP4, src=MiscTileset98_Tiles, size=256, tile=709, rowsize=64
	palette src=MiscTileset98_Pal, size=0, dst=0

MiscTileset99: @ 0x087D61E8
	graphic NO_PAL|BPP4, src=MiscTileset99_Tiles, size=256, tile=709, rowsize=64
	palette src=MiscTileset99_Pal, size=0, dst=0

MiscTileset100: @ 0x087D61FC
	graphic NO_PAL|BPP4, src=MiscTileset100_Tiles, size=256, tile=709, rowsize=64
	palette src=MiscTileset100_Pal, size=0, dst=0

@ エネルギー施設の(ロコモIF直前の照明スイッチ付近の)壁の模様 (tileset: PlantTileset4, ただしパレットは一緒に使用する PlantTileset0 のものを使用してるっぽい)

MiscTileset101: @ 0x087D6210
	graphic NO_PAL|BPP4, src=MiscTileset101_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset101_Pal, size=0, dst=0

MiscTileset102: @ 0x087D6224
	graphic NO_PAL|BPP4, src=MiscTileset102_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset102_Pal, size=0, dst=0

MiscTileset103: @ 0x087D6238
	graphic NO_PAL|BPP4, src=MiscTileset103_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset103_Pal, size=0, dst=0

MiscTileset104: @ 0x087D624C
	graphic NO_PAL|BPP4, src=MiscTileset104_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset104_Pal, size=0, dst=0

MiscTileset105: @ 0x087D6260
	graphic NO_PAL|BPP4, src=MiscTileset105_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset105_Pal, size=0, dst=0

MiscTileset106: @ 0x087D6274
	graphic NO_PAL|BPP4, src=MiscTileset106_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset106_Pal, size=0, dst=0

MiscTileset107: @ 0x087D6288
	graphic NO_PAL|BPP4, src=MiscTileset107_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset107_Pal, size=0, dst=0

MiscTileset108: @ 0x087D629C
	graphic NO_PAL|BPP4, src=MiscTileset108_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset108_Pal, size=0, dst=0

MiscTileset109: @ 0x087D62B0
	graphic NO_PAL|BPP4, src=MiscTileset109_Tiles, size=1024, tile=991, rowsize=256
	palette src=MiscTileset109_Pal, size=0, dst=0

@ fan at Energy Facility (tileset: PlantTileset4)

MiscTileset110: @ 0x087D62C4
	graphic NO_PAL|BPP4, src=MiscTileset110_Tiles, size=1024, tile=883, rowsize=256
	palette src=MiscTileset110_Pal, size=0, dst=0

MiscTileset111: @ 0x087D62D8
	graphic NO_PAL|BPP4, src=MiscTileset111_Tiles, size=1024, tile=883, rowsize=256
	palette src=MiscTileset111_Pal, size=0, dst=0

@ electricity meter at Energy Facility (2個目の照明スイッチ付近) (tileset: PlantTileset0)

MiscTileset112: @ 0x087D62EC
	graphic NO_PAL|BPP4, src=MiscTileset112_Tiles, size=128, tile=360, rowsize=32
	palette src=MiscTileset112_Pal, size=0, dst=0

MiscTileset113: @ 0x087D6300
	graphic NO_PAL|BPP4, src=MiscTileset113_Tiles, size=128, tile=360, rowsize=32
	palette src=MiscTileset113_Pal, size=0, dst=0

MiscTileset114: @ 0x087D6314
	graphic NO_PAL|BPP4, src=MiscTileset114_Tiles, size=128, tile=360, rowsize=32
	palette src=MiscTileset114_Pal, size=0, dst=0

MiscTileset115: @ 0x087D6328
	graphic NO_PAL|BPP4, src=MiscTileset115_Tiles, size=128, tile=360, rowsize=32
	palette src=MiscTileset115_Pal, size=0, dst=0

@ エネルギー施設の前半にある謎の液体 (tileset: PlantTileset4)

MiscTileset116: @ 0x087D633C
	graphic NO_PAL|BPP4, src=MiscTileset116_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset116_Pal, size=0, dst=0

MiscTileset117: @ 0x087D6350
	graphic NO_PAL|BPP4, src=MiscTileset117_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset117_Pal, size=0, dst=0

MiscTileset118: @ 0x087D6364
	graphic NO_PAL|BPP4, src=MiscTileset118_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset118_Pal, size=0, dst=0

MiscTileset119: @ 0x087D6378
	graphic NO_PAL|BPP4, src=MiscTileset119_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset119_Pal, size=0, dst=0

MiscTileset120: @ 0x087D638C
	graphic NO_PAL|BPP4, src=MiscTileset120_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset120_Pal, size=0, dst=0

MiscTileset121: @ 0x087D63A0
	graphic NO_PAL|BPP4, src=MiscTileset121_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset121_Pal, size=0, dst=0

MiscTileset122: @ 0x087D63B4
	graphic NO_PAL|BPP4, src=MiscTileset122_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset122_Pal, size=0, dst=0

MiscTileset123: @ 0x087D63C8
	graphic NO_PAL|BPP4, src=MiscTileset123_Tiles, size=512, tile=512, rowsize=128
	palette src=MiscTileset123_Pal, size=0, dst=0

@ エネルギー施設の(5個目の照明スイッチ付近)のオブジェクト (tileset: PlantTileset4)

MiscTileset124: @ 0x087D63DC
	graphic NO_PAL|BPP4, src=MiscTileset124_Tiles, size=576, tile=855, rowsize=144
	palette src=MiscTileset124_Pal, size=0, dst=0

MiscTileset125: @ 0x087D63F0
	graphic NO_PAL|BPP4, src=MiscTileset125_Tiles, size=576, tile=855, rowsize=144
	palette src=MiscTileset125_Pal, size=0, dst=0

MiscTileset126: @ 0x087D6404
	graphic NO_PAL|BPP4, src=MiscTileset126_Tiles, size=576, tile=855, rowsize=144
	palette src=MiscTileset126_Pal, size=0, dst=0

MiscTileset127: @ 0x087D6418
	graphic NO_PAL|BPP4, src=MiscTileset127_Tiles, size=576, tile=855, rowsize=144
	palette src=MiscTileset127_Pal, size=0, dst=0

@ ミサイル工場のコンベア (tileset: MissileTileset1)

MiscTileset128: @ 0x087D642C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset128_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset128_Pal, size=0, dst=0

MiscTileset129: @ 0x087D6440
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset129_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset129_Pal, size=0, dst=0

MiscTileset130: @ 0x087D6454
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset130_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset130_Pal, size=0, dst=0

MiscTileset131: @ 0x087D6468
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset131_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset131_Pal, size=0, dst=0

MiscTileset132: @ 0x087D647C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset132_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset132_Pal, size=0, dst=0

MiscTileset133: @ 0x087D6490
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset133_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset133_Pal, size=0, dst=0

MiscTileset134: @ 0x087D64A4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset134_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset134_Pal, size=0, dst=0

MiscTileset135: @ 0x087D64B8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset135_Tiles, size=1024, tile=832, rowsize=512
	palette src=MiscTileset135_Pal, size=0, dst=0

@ ミサイル工場開始地点のコンソールパネル (tileset: MissileTileset0)

MiscTileset136: @ 0x087D64CC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset136_Tiles, size=960, tile=49, rowsize=320
	palette src=MiscTileset136_Pal, size=0, dst=0

MiscTileset137: @ 0x087D64E0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset137_Tiles, size=960, tile=49, rowsize=320
	palette src=MiscTileset137_Pal, size=0, dst=0

MiscTileset138: @ 0x087D64F4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset138_Tiles, size=960, tile=49, rowsize=320
	palette src=MiscTileset138_Pal, size=0, dst=0

MiscTileset139: @ 0x087D6508
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset139_Tiles, size=960, tile=49, rowsize=320
	palette src=MiscTileset139_Pal, size=0, dst=0

@ ミサイル内のパトランプ (tileset: MissileTileset3)

MiscTileset140: @ 0x087D651C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset140_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset140_Pal, size=0, dst=0

MiscTileset141: @ 0x087D6530
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset141_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset141_Pal, size=0, dst=0

MiscTileset142: @ 0x087D6544
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset142_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset142_Pal, size=0, dst=0

MiscTileset143: @ 0x087D6558
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset143_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset143_Pal, size=0, dst=0

MiscTileset144: @ 0x087D656C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset144_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset144_Pal, size=0, dst=0

MiscTileset145: @ 0x087D6580
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset145_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset145_Pal, size=0, dst=0

MiscTileset146: @ 0x087D6594
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset146_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset146_Pal, size=0, dst=0

MiscTileset147: @ 0x087D65A8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset147_Tiles, size=384, tile=456, rowsize=384
	palette src=MiscTileset147_Pal, size=0, dst=0

@ ミサイルが着弾した後のビルの煙 (tileset: MissileTileset6)

MiscTileset148: @ 0x087D65BC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset148_Tiles, size=7168, tile=736, rowsize=1024
	palette src=MiscTileset148_Pal, size=0, dst=0

MiscTileset149: @ 0x087D65D0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset149_Tiles, size=7168, tile=736, rowsize=1024
	palette src=MiscTileset149_Pal, size=0, dst=0

MiscTileset150: @ 0x087D65E4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset150_Tiles, size=7168, tile=736, rowsize=1024
	palette src=MiscTileset150_Pal, size=0, dst=0

MiscTileset151: @ 0x087D65F8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset151_Tiles, size=7168, tile=736, rowsize=1024
	palette src=MiscTileset151_Pal, size=0, dst=0

MiscTileset152: @ 0x087D660C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset152_Tiles, size=7168, tile=736, rowsize=1024
	palette src=MiscTileset152_Pal, size=0, dst=0

@ "巨大エレベーター"の巨大エレベーター(tileset: ElevatorTileset2)

MiscTileset153: @ 0x087D6620
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset153_Tiles, size=1920, tile=512, rowsize=320
	palette src=MiscTileset153_Pal, size=0, dst=0

MiscTileset154: @ 0x087D6634
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset154_Tiles, size=1920, tile=512, rowsize=320
	palette src=MiscTileset154_Pal, size=0, dst=0

MiscTileset155: @ 0x087D6648
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset155_Tiles, size=1920, tile=512, rowsize=320
	palette src=MiscTileset155_Pal, size=0, dst=0

MiscTileset156: @ 0x087D665C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset156_Tiles, size=1920, tile=512, rowsize=320
	palette src=MiscTileset156_Pal, size=0, dst=0

MiscTileset157: @ 0x087D6670
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset157_Tiles, size=1920, tile=512, rowsize=320
	palette src=MiscTileset157_Pal, size=0, dst=0

@ アナトレーの森のおめめ (tileset: ForestTileset2)

MiscTileset158: @ 0x087D6684
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset158_Tiles, size=128, tile=213, rowsize=128
	palette src=MiscTileset158_Pal, size=0, dst=0

MiscTileset159: @ 0x087D6698
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset159_Tiles, size=128, tile=213, rowsize=128
	palette src=MiscTileset159_Pal, size=0, dst=0

MiscTileset160: @ 0x087D66AC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset160_Tiles, size=128, tile=213, rowsize=128
	palette src=MiscTileset160_Pal, size=0, dst=0

@ 海上のハイウェイ基地後半の背景の水槽みたいなやつ (tileset: WatersideTileset2)

MiscTileset161: @ 0x087D66C0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset161_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset161_Pal, size=0, dst=0

MiscTileset162: @ 0x087D66D4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset162_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset162_Pal, size=0, dst=0

MiscTileset163: @ 0x087D66E8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset163_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset163_Pal, size=0, dst=0

MiscTileset164: @ 0x087D66FC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset164_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset164_Pal, size=0, dst=0

MiscTileset165: @ 0x087D6710
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset165_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset165_Pal, size=0, dst=0

MiscTileset166: @ 0x087D6724
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset166_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset166_Pal, size=0, dst=0

MiscTileset167: @ 0x087D6738
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset167_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset167_Pal, size=0, dst=0

MiscTileset168: @ 0x087D674C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset168_Tiles, size=2688, tile=256, rowsize=384
	palette src=MiscTileset168_Pal, size=0, dst=0

@ 海上のハイウェイ基地の中ボス部屋のプロペラみたいなやつ (tileset: WatersideTileset2)

MiscTileset169: @ 0x087D6760
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset169_Tiles, size=512, tile=128, rowsize=128
	palette src=MiscTileset169_Pal, size=0, dst=0

MiscTileset170: @ 0x087D6774
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset170_Tiles, size=512, tile=128, rowsize=128
	palette src=MiscTileset170_Pal, size=0, dst=0

MiscTileset171: @ 0x087D6788
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset171_Tiles, size=512, tile=128, rowsize=128
	palette src=MiscTileset171_Pal, size=0, dst=0

@ Volteel Biblio "Electric Cage" (ボスラッシュ部屋), tileset: WeilLaboTileset2

MiscTileset172: @ 0x087D679C
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset172_Tiles, size=2048, tile=16, rowsize=512
	palette src=MiscTileset172_Pal, size=0, dst=0

MiscTileset173: @ 0x087D67B0
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset173_Tiles, size=2048, tile=16, rowsize=512
	palette src=MiscTileset173_Pal, size=0, dst=0

MiscTileset174: @ 0x087D67C4
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset174_Tiles, size=2048, tile=16, rowsize=512
	palette src=MiscTileset174_Pal, size=0, dst=0

MiscTileset175: @ 0x087D67D8
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset175_Tiles, size=2048, tile=16, rowsize=512
	palette src=MiscTileset175_Pal, size=0, dst=0

MiscTileset176: @ 0x087D67EC
	graphic MAP2D|NO_PAL|BPP4, src=MiscTileset176_Tiles, size=2048, tile=16, rowsize=512
	palette src=MiscTileset176_Pal, size=0, dst=0

MiscTileset0_Tiles: .incbin "data/tilesets/misc/lava0/0.4bpp"
MiscTileset0_Pal:

MiscTileset1_Tiles: .incbin "data/tilesets/misc/lava0/1.4bpp"
MiscTileset1_Pal:

MiscTileset2_Tiles: .incbin "data/tilesets/misc/lava0/2.4bpp"
MiscTileset2_Pal:

MiscTileset3_Tiles: .incbin "data/tilesets/misc/lava0/3.4bpp"
MiscTileset3_Pal:

MiscTileset4_Tiles: .incbin "data/tilesets/misc/lava0/4.4bpp"
MiscTileset4_Pal:

MiscTileset5_Tiles: .incbin "data/tilesets/misc/screwspike/5.4bpp"
MiscTileset5_Pal:

MiscTileset6_Tiles: .incbin "data/tilesets/misc/screwspike/6.4bpp"
MiscTileset6_Pal:

MiscTileset7_Tiles: .incbin "data/tilesets/misc/screwspike/7.4bpp"
MiscTileset7_Pal:

MiscTileset8_Tiles: .incbin "data/tilesets/misc/screwspike/8.4bpp"
MiscTileset8_Pal:

MiscTileset9_Tiles: .incbin "data/tilesets/misc/lava_glass/0.4bpp"
MiscTileset9_Pal:

MiscTileset10_Tiles: .incbin "data/tilesets/misc/lava_glass/1.4bpp"
MiscTileset10_Pal:

MiscTileset11_Tiles: .incbin "data/tilesets/misc/lava_glass/2.4bpp"
MiscTileset11_Pal:

MiscTileset12_Tiles: .incbin "data/tilesets/misc/lava_glass/3.4bpp"
MiscTileset12_Pal:

MiscTileset13_Tiles: .incbin "data/tilesets/misc/lava_glass/4.4bpp"
MiscTileset13_Pal:

MiscTileset14_Tiles: .incbin "data/tilesets/misc/screwspike14/0.4bpp"
MiscTileset14_Pal:

MiscTileset15_Tiles: .incbin "data/tilesets/misc/screwspike14/1.4bpp"
MiscTileset15_Pal:

MiscTileset16_Tiles: .incbin "data/tilesets/misc/screwspike14/2.4bpp"
MiscTileset16_Pal:

MiscTileset17_Tiles: .incbin "data/tilesets/misc/screwspike14/3.4bpp"
MiscTileset17_Pal:

MiscTileset18_Tiles: .incbin "data/tilesets/misc/eruption/0.4bpp"
MiscTileset18_Pal:

MiscTileset19_Tiles: .incbin "data/tilesets/misc/eruption/1.4bpp"
MiscTileset19_Pal:

MiscTileset20_Tiles: .incbin "data/tilesets/misc/eruption/2.4bpp"
MiscTileset20_Pal:

MiscTileset21_Tiles: .incbin "data/tilesets/misc/eruption/3.4bpp"
MiscTileset21_Pal:

MiscTileset22_Tiles: .incbin "data/tilesets/misc/eruption/4.4bpp"
MiscTileset22_Pal:

MiscTileset23_Tiles: .incbin "data/tilesets/misc/eruption/5.4bpp"
MiscTileset23_Pal:

MiscTileset24_Tiles: .incbin "data/tilesets/misc/eruption/6.4bpp"
MiscTileset24_Pal:

MiscTileset25_Tiles: .incbin "data/tilesets/misc/lavariver/0.4bpp"
MiscTileset25_Pal:

MiscTileset26_Tiles: .incbin "data/tilesets/misc/lavariver/1.4bpp"
MiscTileset26_Pal:

MiscTileset27_Tiles: .incbin "data/tilesets/misc/lavariver/2.4bpp"
MiscTileset27_Pal:

MiscTileset28_Tiles: .incbin "data/tilesets/misc/lavariver/3.4bpp"
MiscTileset28_Pal:

MiscTileset33_Tiles: .incbin "data/tilesets/misc/repair_factory_conveyor/0.4bpp"
MiscTileset33_Pal:

MiscTileset34_Tiles: .incbin "data/tilesets/misc/repair_factory_conveyor/1.4bpp"
MiscTileset34_Pal:

MiscTileset35_Tiles: .incbin "data/tilesets/misc/repair_factory_conveyor/2.4bpp"
MiscTileset35_Pal:

MiscTileset36_Tiles: .incbin "data/tilesets/misc/repair_factory_conveyor/3.4bpp"
MiscTileset36_Pal:

MiscTileset37_Tiles: .incbin "data/tilesets/misc/iron_scrap/0.4bpp"
MiscTileset37_Pal:

MiscTileset38_Tiles: .incbin "data/tilesets/misc/iron_scrap/1.4bpp"
MiscTileset38_Pal:

MiscTileset39_Tiles: .incbin "data/tilesets/misc/iron_scrap/2.4bpp"
MiscTileset39_Pal:

MiscTileset40_Tiles: .incbin "data/tilesets/misc/iron_scrap/3.4bpp"
MiscTileset40_Pal:

MiscTileset41_Tiles: .incbin "data/tilesets/misc/iron_scrap/4.4bpp"
MiscTileset41_Pal:

MiscTileset42_Tiles: .incbin "data/tilesets/misc/mushroom1/0.4bpp"
MiscTileset42_Pal:

MiscTileset43_Tiles: .incbin "data/tilesets/misc/mushroom1/1.4bpp"
MiscTileset43_Pal:

MiscTileset44_Tiles: .incbin "data/tilesets/misc/mushroom1/2.4bpp"
MiscTileset44_Pal:

MiscTileset45_Tiles: .incbin "data/tilesets/misc/mushroom1/3.4bpp"
MiscTileset45_Pal:

MiscTileset46_Tiles: .incbin "data/tilesets/misc/mushroom1/4.4bpp"
MiscTileset46_Pal:

MiscTileset47_Tiles: .incbin "data/tilesets/misc/mushroom2/0.4bpp"
MiscTileset47_Pal:

MiscTileset48_Tiles: .incbin "data/tilesets/misc/mushroom2/1.4bpp"
MiscTileset48_Pal:

MiscTileset49_Tiles: .incbin "data/tilesets/misc/mushroom2/2.4bpp"
MiscTileset49_Pal:

MiscTileset50_Tiles: .incbin "data/tilesets/misc/mushroom2/3.4bpp"
MiscTileset50_Pal:

MiscTileset51_Tiles: .incbin "data/tilesets/misc/mushroom3/0.4bpp"
MiscTileset51_Pal:

MiscTileset52_Tiles: .incbin "data/tilesets/misc/mushroom3/1.4bpp"
MiscTileset52_Pal:

MiscTileset53_Tiles: .incbin "data/tilesets/misc/mushroom3/2.4bpp"
MiscTileset53_Pal:

MiscTileset54_Tiles: .incbin "data/tilesets/misc/mushroom3/3.4bpp"
MiscTileset54_Pal:

MiscTileset55_Tiles: .incbin "data/tilesets/misc/mushroom3/4.4bpp"
MiscTileset55_Pal:

MiscTileset56_Tiles: .incbin "data/tilesets/misc/wood56/0.4bpp"
MiscTileset56_Pal:

MiscTileset57_Tiles: .incbin "data/tilesets/misc/wood56/1.4bpp"
MiscTileset57_Pal:

MiscTileset58_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/0.4bpp"
MiscTileset58_Pal:

MiscTileset59_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/1.4bpp"
MiscTileset59_Pal:

MiscTileset60_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/2.4bpp"
MiscTileset60_Pal:

MiscTileset61_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/3.4bpp"
MiscTileset61_Pal:

MiscTileset62_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/4.4bpp"
MiscTileset62_Pal:

MiscTileset63_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/5.4bpp"
MiscTileset63_Pal:

MiscTileset64_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/6.4bpp"
MiscTileset64_Pal:

MiscTileset65_Tiles: .incbin "data/tilesets/misc/cmd_teleporter_emission/7.4bpp"
MiscTileset65_Pal:

MiscTileset66_Tiles: .incbin "data/tilesets/misc/frontlinebase_pipeline/0.4bpp"
MiscTileset66_Pal:

MiscTileset67_Tiles: .incbin "data/tilesets/misc/frontlinebase_pipeline/1.4bpp"
MiscTileset67_Pal:

MiscTileset68_Tiles: .incbin "data/tilesets/misc/frontlinebase_pipeline/2.4bpp"
MiscTileset68_Pal:

MiscTileset69_Tiles: .incbin "data/tilesets/misc/frontlinebase_pipeline/3.4bpp"
MiscTileset69_Pal:

MiscTileset70_Tiles: .incbin "data/tilesets/misc/frontlinebase_pipeline/4.4bpp"
MiscTileset70_Pal:

MiscTileset71_Tiles: .incbin "data/tilesets/misc/frontlinebase_pipeline/5.4bpp"
MiscTileset71_Pal:

MiscTileset72_Tiles: .incbin "data/tilesets/misc/electricleakage/0.4bpp"
MiscTileset72_Pal:

MiscTileset73_Tiles: .incbin "data/tilesets/misc/electricleakage/1.4bpp"
MiscTileset73_Pal:

MiscTileset74_Tiles: .incbin "data/tilesets/misc/electricleakage/2.4bpp"
MiscTileset74_Pal:

MiscTileset75_Tiles: .incbin "data/tilesets/misc/electricleakage/3.4bpp"
MiscTileset75_Pal:

MiscTileset76_Tiles: .incbin "data/tilesets/misc/electricleakage/4.4bpp"
MiscTileset76_Pal:

MiscTileset77_Tiles: .incbin "data/tilesets/misc/electricleakage/5.4bpp"
MiscTileset77_Pal:

MiscTileset78_Tiles: .incbin "data/tilesets/misc/elecarc/0.4bpp"
MiscTileset78_Pal:

MiscTileset79_Tiles: .incbin "data/tilesets/misc/elecarc/1.4bpp"
MiscTileset79_Pal:

MiscTileset80_Tiles: .incbin "data/tilesets/misc/elecarc/2.4bpp"
MiscTileset80_Pal:

MiscTileset81_Tiles: .incbin "data/tilesets/misc/elecarc/3.4bpp"
MiscTileset81_Pal:

MiscTileset82_Tiles: .incbin "data/tilesets/misc/elecarc/4.4bpp"
MiscTileset82_Pal:

MiscTileset83_Tiles: .incbin "data/tilesets/misc/eleccage/0.4bpp"
MiscTileset83_Pal:

MiscTileset84_Tiles: .incbin "data/tilesets/misc/eleccage/1.4bpp"
MiscTileset84_Pal:

MiscTileset85_Tiles: .incbin "data/tilesets/misc/eleccage/2.4bpp"
MiscTileset85_Pal:

MiscTileset86_Tiles: .incbin "data/tilesets/misc/eleccage/3.4bpp"
MiscTileset86_Pal:

MiscTileset87_Tiles: .incbin "data/tilesets/misc/eleccage/4.4bpp"
MiscTileset87_Pal:

MiscTileset88_Tiles: .incbin "data/tilesets/misc/prologue_snow/0.4bpp"
MiscTileset88_Pal:

MiscTileset89_Tiles: .incbin "data/tilesets/misc/prologue_snow/1.4bpp"
MiscTileset89_Pal:

MiscTileset90_Tiles: .incbin "data/tilesets/misc/prologue_snow/2.4bpp"
MiscTileset90_Pal:

MiscTileset91_Tiles: .incbin "data/tilesets/misc/prologue_snow/3.4bpp"
MiscTileset91_Pal:

MiscTileset92_Tiles: .incbin "data/tilesets/misc/factory92.4bpp"
MiscTileset92_Pal:

MiscTileset93_Tiles: .incbin "data/tilesets/misc/unk93/0.4bpp"
MiscTileset93_Pal:

MiscTileset94_Tiles: .incbin "data/tilesets/misc/unk93/1.4bpp"
MiscTileset94_Pal:

MiscTileset95_Tiles: .incbin "data/tilesets/misc/unk93/2.4bpp"
MiscTileset95_Pal:

MiscTileset96_Tiles: .incbin "data/tilesets/misc/unk93/3.4bpp"
MiscTileset96_Pal:

MiscTileset97_Tiles: .incbin "data/tilesets/misc/unk93/4.4bpp"
MiscTileset97_Pal:

MiscTileset98_Tiles: .incbin "data/tilesets/misc/energyfacilitycrystal/0.4bpp"
MiscTileset98_Pal:

MiscTileset99_Tiles: .incbin "data/tilesets/misc/energyfacilitycrystal/1.4bpp"
MiscTileset99_Pal:

MiscTileset100_Tiles: .incbin "data/tilesets/misc/energyfacilitycrystal/2.4bpp"
MiscTileset100_Pal:

MiscTileset101_Tiles: .incbin "data/tilesets/misc/unk101/0.4bpp"
MiscTileset101_Pal:

MiscTileset102_Tiles: .incbin "data/tilesets/misc/unk101/1.4bpp"
MiscTileset102_Pal:

MiscTileset103_Tiles: .incbin "data/tilesets/misc/unk101/2.4bpp"
MiscTileset103_Pal:

MiscTileset104_Tiles: .incbin "data/tilesets/misc/unk101/3.4bpp"
MiscTileset104_Pal:

MiscTileset105_Tiles: .incbin "data/tilesets/misc/unk101/4.4bpp"
MiscTileset105_Pal:

MiscTileset106_Tiles: .incbin "data/tilesets/misc/unk101/5.4bpp"
MiscTileset106_Pal:

MiscTileset107_Tiles: .incbin "data/tilesets/misc/unk101/6.4bpp"
MiscTileset107_Pal:

MiscTileset108_Tiles: .incbin "data/tilesets/misc/unk101/7.4bpp"
MiscTileset108_Pal:

MiscTileset109_Tiles: .incbin "data/tilesets/misc/unk101/8.4bpp"
MiscTileset109_Pal:

MiscTileset110_Tiles: .incbin "data/tilesets/misc/fan/0.4bpp"
MiscTileset110_Pal:

MiscTileset111_Tiles: .incbin "data/tilesets/misc/fan/1.4bpp"
MiscTileset111_Pal:

MiscTileset112_Tiles: .incbin "data/tilesets/misc/elecmeter/0.4bpp"
MiscTileset112_Pal:

MiscTileset113_Tiles: .incbin "data/tilesets/misc/elecmeter/1.4bpp"
MiscTileset113_Pal:

MiscTileset114_Tiles: .incbin "data/tilesets/misc/elecmeter/2.4bpp"
MiscTileset114_Pal:

MiscTileset115_Tiles: .incbin "data/tilesets/misc/elecmeter/3.4bpp"
MiscTileset115_Pal:

MiscTileset116_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/0.4bpp"
MiscTileset116_Pal:

MiscTileset117_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/1.4bpp"
MiscTileset117_Pal:

MiscTileset118_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/2.4bpp"
MiscTileset118_Pal:

MiscTileset119_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/3.4bpp"
MiscTileset119_Pal:

MiscTileset120_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/4.4bpp"
MiscTileset120_Pal:

MiscTileset121_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/5.4bpp"
MiscTileset121_Pal:

MiscTileset122_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/6.4bpp"
MiscTileset122_Pal:

MiscTileset123_Tiles: .incbin "data/tilesets/misc/energyfacilityliquid/7.4bpp"
MiscTileset123_Pal:

MiscTileset124_Tiles: .incbin "data/tilesets/misc/energyfacility124/0.4bpp"
MiscTileset124_Pal:

MiscTileset125_Tiles: .incbin "data/tilesets/misc/energyfacility124/1.4bpp"
MiscTileset125_Pal:

MiscTileset126_Tiles: .incbin "data/tilesets/misc/energyfacility124/2.4bpp"
MiscTileset126_Pal:

MiscTileset127_Tiles: .incbin "data/tilesets/misc/energyfacility124/3.4bpp"
MiscTileset127_Pal:

MiscTileset128_Tiles: .incbin "data/tilesets/misc/missile_conveyor/0.4bpp"
MiscTileset128_Pal:

MiscTileset129_Tiles: .incbin "data/tilesets/misc/missile_conveyor/1.4bpp"
MiscTileset129_Pal:

MiscTileset130_Tiles: .incbin "data/tilesets/misc/missile_conveyor/2.4bpp"
MiscTileset130_Pal:

MiscTileset131_Tiles: .incbin "data/tilesets/misc/missile_conveyor/3.4bpp"
MiscTileset131_Pal:

MiscTileset132_Tiles: .incbin "data/tilesets/misc/missile_conveyor/4.4bpp"
MiscTileset132_Pal:

MiscTileset133_Tiles: .incbin "data/tilesets/misc/missile_conveyor/5.4bpp"
MiscTileset133_Pal:

MiscTileset134_Tiles: .incbin "data/tilesets/misc/missile_conveyor/6.4bpp"
MiscTileset134_Pal:

MiscTileset135_Tiles: .incbin "data/tilesets/misc/missile_conveyor/7.4bpp"
MiscTileset135_Pal:

MiscTileset136_Tiles: .incbin "data/tilesets/misc/missile_console/0.4bpp"
MiscTileset136_Pal:

MiscTileset137_Tiles: .incbin "data/tilesets/misc/missile_console/1.4bpp"
MiscTileset137_Pal:

MiscTileset138_Tiles: .incbin "data/tilesets/misc/missile_console/2.4bpp"
MiscTileset138_Pal:

MiscTileset139_Tiles: .incbin "data/tilesets/misc/missile_console/3.4bpp"
MiscTileset139_Pal:

MiscTileset140_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/0.4bpp"
MiscTileset140_Pal:

MiscTileset141_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/1.4bpp"
MiscTileset141_Pal:

MiscTileset142_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/2.4bpp"
MiscTileset142_Pal:

MiscTileset143_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/3.4bpp"
MiscTileset143_Pal:

MiscTileset144_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/4.4bpp"
MiscTileset144_Pal:

MiscTileset145_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/5.4bpp"
MiscTileset145_Pal:

MiscTileset146_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/6.4bpp"
MiscTileset146_Pal:

MiscTileset147_Tiles: .incbin "data/tilesets/misc/missile_beacon_light/7.4bpp"
MiscTileset147_Pal:

MiscTileset148_Tiles: .incbin "data/tilesets/misc/missile_building_smoke/0.4bpp"
MiscTileset148_Pal:

MiscTileset149_Tiles: .incbin "data/tilesets/misc/missile_building_smoke/1.4bpp"
MiscTileset149_Pal:

MiscTileset150_Tiles: .incbin "data/tilesets/misc/missile_building_smoke/2.4bpp"
MiscTileset150_Pal:

MiscTileset151_Tiles: .incbin "data/tilesets/misc/missile_building_smoke/3.4bpp"
MiscTileset151_Pal:

MiscTileset152_Tiles: .incbin "data/tilesets/misc/missile_building_smoke/4.4bpp"
MiscTileset152_Pal:

MiscTileset153_Tiles: .incbin "data/tilesets/misc/giant_elevator_platform/0.4bpp"
MiscTileset153_Pal:

MiscTileset154_Tiles: .incbin "data/tilesets/misc/giant_elevator_platform/1.4bpp"
MiscTileset154_Pal:

MiscTileset155_Tiles: .incbin "data/tilesets/misc/giant_elevator_platform/2.4bpp"
MiscTileset155_Pal:

MiscTileset156_Tiles: .incbin "data/tilesets/misc/giant_elevator_platform/3.4bpp"
MiscTileset156_Pal:

MiscTileset157_Tiles: .incbin "data/tilesets/misc/giant_elevator_platform/4.4bpp"
MiscTileset157_Pal:

MiscTileset158_Tiles: .incbin "data/tilesets/misc/anatre_sphere_crystal/0.4bpp"
MiscTileset158_Pal:

MiscTileset159_Tiles: .incbin "data/tilesets/misc/anatre_sphere_crystal/1.4bpp"
MiscTileset159_Pal:

MiscTileset160_Tiles: .incbin "data/tilesets/misc/anatre_sphere_crystal/2.4bpp"
MiscTileset160_Pal:

MiscTileset161_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/0.4bpp"
MiscTileset161_Pal:

MiscTileset162_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/1.4bpp"
MiscTileset162_Pal:

MiscTileset163_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/2.4bpp"
MiscTileset163_Pal:

MiscTileset164_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/3.4bpp"
MiscTileset164_Pal:

MiscTileset165_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/4.4bpp"
MiscTileset165_Pal:

MiscTileset166_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/5.4bpp"
MiscTileset166_Pal:

MiscTileset167_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/6.4bpp"
MiscTileset167_Pal:

MiscTileset168_Tiles: .incbin "data/tilesets/misc/ocean_aquarium/7.4bpp"
MiscTileset168_Pal:

MiscTileset169_Tiles: .incbin "data/tilesets/misc/ocean_propeller_pump/0.4bpp"
MiscTileset169_Pal:

MiscTileset170_Tiles: .incbin "data/tilesets/misc/ocean_propeller_pump/1.4bpp"
MiscTileset170_Pal:

MiscTileset171_Tiles: .incbin "data/tilesets/misc/ocean_propeller_pump/2.4bpp"
MiscTileset171_Pal:

MiscTileset172_Tiles: .incbin "data/tilesets/misc/eleccage2/0.4bpp"
MiscTileset172_Pal:

MiscTileset173_Tiles: .incbin "data/tilesets/misc/eleccage2/1.4bpp"
MiscTileset173_Pal:

MiscTileset174_Tiles: .incbin "data/tilesets/misc/eleccage2/2.4bpp"
MiscTileset174_Pal:

MiscTileset175_Tiles: .incbin "data/tilesets/misc/eleccage2/3.4bpp"
MiscTileset175_Pal:

MiscTileset176_Tiles: .incbin "data/tilesets/misc/eleccage2/4.4bpp"
MiscTileset176_Pal:
