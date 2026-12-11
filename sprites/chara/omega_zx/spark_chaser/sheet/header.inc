.balign 4, 0

.global gCharaGraphics_omega_zx_spark_chaser
gCharaGraphics_omega_zx_spark_chaser:
OmegaZxSparkChaser0: @ Graphic 0
	graphic BPP4, src=OmegaZxSparkChaser0_Tiles, size=480, tile=729, rowsize=120
	palette src=OmegaZxSparkChaser0_Pal, size=32, dst=7

OmegaZxSparkChaser0_Tiles: .incbin "sprites/chara/omega_zx/spark_chaser/sheet/0.4bpp"
OmegaZxSparkChaser0_Pal: .incbin "sprites/chara/omega_zx/spark_chaser/sheet/0.gbapal"
