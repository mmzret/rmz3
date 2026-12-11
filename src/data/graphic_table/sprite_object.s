  .include "asm/macros.inc"

.section .rodata
.balign 4, 0

.global gObjectGraphics
gObjectGraphics:
CommonEffect: @ Graphic 0
	graphic LZ77|BPP4, src=CommonEffect_Tiles, size=2816, tile=160, rowsize=1592
	palette src=CommonEffect_Pal, size=64, dst=14

Object1: @ Graphic 1
	graphic LZ77|BPP4, src=Object1_Tiles, size=1328, tile=512, rowsize=400
	palette src=Object1_Pal, size=32, dst=8

Lemon: @ Graphic 2
	graphic LZ77|BPP4|NO_PAL, src=Lemon_Tiles, size=96, tile=359, rowsize=24
	palette src=Lemon_Pal, size=0, dst=14

EmotionBubble: @ Graphic 3
	graphic BPP4|NO_PAL, src=EmotionBubble_Tiles, size=192, tile=362, rowsize=48
	palette src=EmotionBubble_Pal, size=0, dst=14

ShotCounter: @ Graphic 4
	graphic BPP4, src=ShotCounter_Tiles, size=1792, tile=512, rowsize=448
	palette src=ShotCounter_Pal, size=32, dst=4

Gravel: @ Graphic 5
	graphic LZ77|BPP4, src=Gravel_Tiles, size=128, tile=896, rowsize=56
	palette src=Gravel_Pal, size=32, dst=5

EnemyBatring: @ Graphic 6
	graphic BPP4, src=EnemyBatring_Tiles, size=3104, tile=512, rowsize=776
	palette src=EnemyBatring_Pal, size=32, dst=4

EnemyGrandCannon: @ Graphic 7
	graphic BPP4, src=EnemyGrandCannon_Tiles, size=1312, tile=512, rowsize=328
	palette src=EnemyGrandCannon_Pal, size=32, dst=4

EnemyPillarCannon: @ Graphic 8
	graphic BPP4, src=EnemyPillarCannon_Tiles, size=2240, tile=512, rowsize=560
	palette src=EnemyPillarCannon_Pal, size=32, dst=4

OmegaWhiteHand: @ Graphic 9
	graphic LZ77|BPP4, src=OmegaWhiteHand_Tiles, size=2228, tile=512, rowsize=1056
	palette src=OmegaWhiteHand_Pal, size=32, dst=4

OmegaWhiteRing: @ Graphic 10
	graphic LZ77|BPP4, src=OmegaWhiteRing_Tiles, size=1940, tile=644, rowsize=992
	palette src=OmegaWhiteRing_Pal, size=32, dst=5

OmegaWhiteRecover: @ Graphic 11
	graphic LZ77|BPP4, src=OmegaWhiteRecover_Tiles, size=880, tile=768, rowsize=304
	palette src=OmegaWhiteRecover_Pal, size=32, dst=6

OmegaWhiteRubble: @ Graphic 12
	graphic BPP4, src=OmegaWhiteRubble_Tiles, size=640, tile=806, rowsize=160
	palette src=OmegaWhiteRubble_Pal, size=32, dst=7

EnemyShrimpolin: @ Graphic 13
	graphic BPP4, src=EnemyShrimpolin_Tiles, size=4096, tile=512, rowsize=1024
	palette src=EnemyShrimpolin_Pal, size=64, dst=4

MenuChipIcon: @ Graphic 14
	graphic LZ77|BPP4, src=MenuChipIcon_Tiles, size=2608, tile=512, rowsize=976
	palette src=MenuChipIcon_Pal, size=64, dst=4

MenuMainMenu: @ Graphic 15
	graphic LZ77|BPP4, src=MenuMainMenu_Tiles, size=1444, tile=634, rowsize=824
	palette src=MenuMainMenu_Pal, size=32, dst=6

EnemyIcebonIcebon: @ Graphic 16
	graphic BPP4, src=EnemyIcebonIcebon_Tiles, size=1248, tile=512, rowsize=312
	palette src=EnemyIcebonIcebon_Pal, size=32, dst=4

EnemyIcebonIce: @ Graphic 17
	graphic BPP4, src=EnemyIcebonIce_Tiles, size=2080, tile=548, rowsize=520
	palette src=EnemyIcebonIce_Pal, size=32, dst=5

Door2dBlue: @ Graphic 18
	graphic BPP4, src=Door2dBlue_Tiles, size=1024, tile=480, rowsize=256
	palette src=Door2dBlue_Pal, size=32, dst=10

EnemyPantheonHunter: @ Graphic 19
	graphic BPP4, src=EnemyPantheonHunter_Tiles, size=3840, tile=512, rowsize=960
	palette src=EnemyPantheonHunter_Pal, size=32, dst=4

EnemyPantheonGuardian: @ Graphic 20
	graphic BPP4, src=EnemyPantheonGuardian_Tiles, size=4928, tile=512, rowsize=1232
	palette src=EnemyPantheonGuardian_Pal, size=32, dst=4

EnemyTopGabyoall: @ Graphic 21
	graphic BPP4, src=EnemyTopGabyoall_Tiles, size=1024, tile=512, rowsize=256
	palette src=EnemyTopGabyoall_Pal, size=32, dst=4

EnemyFlopper: @ Graphic 22
	graphic BPP4, src=EnemyFlopper_Tiles, size=512, tile=512, rowsize=128
	palette src=EnemyFlopper_Pal, size=32, dst=4

EnemyGyroCannon: @ Graphic 23
	graphic BPP4, src=EnemyGyroCannon_Tiles, size=3040, tile=512, rowsize=760
	palette src=EnemyGyroCannon_Pal, size=32, dst=4

EnemySharksealX: @ Graphic 24
	graphic BPP4, src=EnemySharksealX_Tiles, size=2880, tile=908, rowsize=720
	palette src=EnemySharksealX_Pal, size=64, dst=9

EnemyLamplort: @ Graphic 25
	graphic BPP4, src=EnemyLamplort_Tiles, size=4992, tile=512, rowsize=1248
	palette src=EnemyLamplort_Pal, size=32, dst=4

ElementEffectThunder: @ Graphic 26
	graphic LZ77|BPP4|NO_PAL, src=ElementEffectThunder_Tiles, size=448, tile=420, rowsize=176
	palette src=ElementEffectThunder_Pal, size=0, dst=15

ElementEffectFlame: @ Graphic 27
	graphic LZ77|BPP4|NO_PAL, src=ElementEffectFlame_Tiles, size=608, tile=420, rowsize=176
	palette src=ElementEffectFlame_Pal, size=0, dst=14

ElementEffectIce: @ Graphic 28
	graphic LZ77|BPP4|NO_PAL, src=ElementEffectIce_Tiles, size=240, tile=412, rowsize=64
	palette src=ElementEffectIce_Pal, size=0, dst=15

EnemyLemmingles: @ Graphic 29
	graphic BPP4, src=EnemyLemmingles_Tiles, size=2560, tile=533, rowsize=640
	palette src=EnemyLemmingles_Pal, size=32, dst=4

EnemyLemminglesNest: @ Graphic 30
	graphic BPP4, src=EnemyLemminglesNest_Tiles, size=672, tile=512, rowsize=168
	palette src=EnemyLemminglesNest_Pal, size=32, dst=5

VolcanoBomb: @ Graphic 31
	graphic BPP4, src=VolcanoBomb_Tiles, size=512, tile=512, rowsize=128
	palette src=VolcanoBomb_Pal, size=32, dst=4

Object32: @ Graphic 32
	graphic BPP4, src=Object32_Tiles, size=1984, tile=512, rowsize=496
	palette src=Object32_Pal, size=32, dst=4

FefnirFireball: @ Graphic 33
	graphic LZ77|BPP4, src=FefnirFireball_Tiles, size=472, tile=512, rowsize=200
	palette src=FefnirFireball_Pal, size=32, dst=4

EnemyCarryarm: @ Graphic 34
	graphic LZ77|BPP4, src=EnemyCarryarm_Tiles, size=920, tile=537, rowsize=320
	palette src=EnemyCarryarm_Pal, size=32, dst=5

ContainerContainer: @ Graphic 35
	graphic LZ77|BPP4, src=ContainerContainer_Tiles, size=440, tile=577, rowsize=160
	palette src=ContainerContainer_Pal, size=32, dst=6

Childre36: @ Graphic 36
	graphic LZ77|BPP4, src=Childre36_Tiles, size=672, tile=640, rowsize=272
	palette src=Childre36_Pal, size=32, dst=5

ChildreEarShot: @ Graphic 37
	graphic LZ77|BPP4, src=ChildreEarShot_Tiles, size=1508, tile=674, rowsize=936
	palette src=ChildreEarShot_Pal, size=32, dst=6

Childre38: @ Graphic 38
	graphic LZ77|BPP4, src=Childre38_Tiles, size=820, tile=800, rowsize=440
	palette src=Childre38_Pal, size=32, dst=7

EnemyPantheonAqua: @ Graphic 39
	graphic BPP4, src=EnemyPantheonAqua_Tiles, size=3072, tile=512, rowsize=768
	palette src=EnemyPantheonAqua_Pal, size=32, dst=4

EnemySnakecord: @ Graphic 40
	graphic BPP4, src=EnemySnakecord_Tiles, size=2816, tile=512, rowsize=704
	palette src=EnemySnakecord_Pal, size=32, dst=4

Hammer: @ Graphic 41
	graphic BPP4, src=Hammer_Tiles, size=544, tile=512, rowsize=136
	palette src=Hammer_Pal, size=32, dst=4

EnemyPurpleNerple: @ Graphic 42
	graphic BPP4, src=EnemyPurpleNerple_Tiles, size=1024, tile=832, rowsize=256
	palette src=EnemyPurpleNerple_Pal, size=32, dst=8

WormerBody: @ Graphic 43
	graphic LZ77|BPP4, src=WormerBody_Tiles, size=3948, tile=512, rowsize=1792
	palette src=WormerBody_Pal, size=64, dst=4

WormerRockDrone: @ Graphic 44
	graphic LZ77|BPP4, src=WormerRockDrone_Tiles, size=816, tile=768, rowsize=304
	palette src=WormerRockDrone_Pal, size=64, dst=6

MinigamePhantomMine: @ Graphic 45
	graphic BPP4, src=MinigamePhantomMine_Tiles, size=448, tile=644, rowsize=112
	palette src=MinigamePhantomMine_Pal, size=32, dst=7

EnemyVolcaire: @ Graphic 46
	graphic BPP4, src=EnemyVolcaire_Tiles, size=3360, tile=512, rowsize=840
	palette src=EnemyVolcaire_Pal, size=32, dst=4

EnemyTileCannon: @ Graphic 47
	graphic BPP4, src=EnemyTileCannon_Tiles, size=2560, tile=512, rowsize=640
	palette src=EnemyTileCannon_Pal, size=32, dst=4

BabyElf48: @ Graphic 48
	graphic LZ77|BPP4, src=BabyElf48_Tiles, size=388, tile=512, rowsize=160
	palette src=BabyElf48_Pal, size=32, dst=4

BabyElf49: @ Graphic 49
	graphic LZ77|BPP4, src=BabyElf49_Tiles, size=1612, tile=544, rowsize=616
	palette src=BabyElf49_Pal, size=32, dst=5

BabyElf50: @ Graphic 50
	graphic LZ77|BPP4, src=BabyElf50_Tiles, size=896, tile=640, rowsize=512
	palette src=BabyElf50_Pal, size=64, dst=7

BabyElf51: @ Graphic 51
	graphic LZ77|BPP4, src=BabyElf51_Tiles, size=2016, tile=704, rowsize=1224
	palette src=BabyElf51_Pal, size=32, dst=9

BabyElf52: @ Graphic 52
	graphic LZ77|BPP4, src=BabyElf52_Tiles, size=1680, tile=864, rowsize=1024
	palette src=BabyElf52_Pal, size=32, dst=5

EnemyShelluno: @ Graphic 53
	graphic BPP4, src=EnemyShelluno_Tiles, size=1472, tile=908, rowsize=368
	palette src=EnemyShelluno_Pal, size=64, dst=9

DeathtanzRock: @ Graphic 54
	graphic LZ77|BPP4, src=DeathtanzRock_Tiles, size=1276, tile=768, rowsize=512
	palette src=DeathtanzRock_Pal, size=32, dst=5

DeathtanzProjectile: @ Graphic 55
	graphic LZ77|BPP4, src=DeathtanzProjectile_Tiles, size=1208, tile=832, rowsize=1040
	palette src=DeathtanzProjectile_Pal, size=128, dst=6

EnemyHeavyCannon: @ Graphic 56
	graphic BPP4, src=EnemyHeavyCannon_Tiles, size=1984, tile=512, rowsize=496
	palette src=EnemyHeavyCannon_Pal, size=32, dst=4

VolcanoGeyser: @ Graphic 57
	graphic BPP4, src=VolcanoGeyser_Tiles, size=4640, tile=512, rowsize=1160
	palette src=VolcanoGeyser_Pal, size=32, dst=4

VolcanoGeyserPlatform: @ Graphic 58
	graphic BPP4, src=VolcanoGeyserPlatform_Tiles, size=960, tile=704, rowsize=240
	palette src=VolcanoGeyserPlatform_Pal, size=32, dst=5

VolcanoLavaRiverPlatform: @ Graphic 59
	graphic BPP4, src=VolcanoLavaRiverPlatform_Tiles, size=768, tile=512, rowsize=192
	palette src=VolcanoLavaRiverPlatform_Pal, size=32, dst=4

ExlifeIndicator: @ Graphic 60
	graphic LZ77|BPP4|NO_PAL, src=ExlifeIndicator_Tiles, size=480, tile=48, rowsize=384
	palette src=ExlifeIndicator_Pal, size=0, dst=14

Object61: @ Graphic 61
	graphic BPP4|NO_PAL, src=Object61_Tiles, size=928, tile=512, rowsize=232
	palette src=Object61_Pal, size=0, dst=13

EnemyBeetank: @ Graphic 62
	graphic BPP4, src=EnemyBeetank_Tiles, size=3200, tile=640, rowsize=800
	palette src=EnemyBeetank_Pal, size=32, dst=5

EnemySwordy: @ Graphic 63
	graphic BPP4, src=EnemySwordy_Tiles, size=2432, tile=640, rowsize=608
	palette src=EnemySwordy_Pal, size=32, dst=5

Iceball: @ Graphic 64
	graphic LZ77|BPP4, src=Iceball_Tiles, size=732, tile=808, rowsize=248
	palette src=Iceball_Pal, size=32, dst=8

EnemyPuffyBody: @ Graphic 65
	graphic BPP4, src=EnemyPuffyBody_Tiles, size=960, tile=640, rowsize=240
	palette src=EnemyPuffyBody_Pal, size=32, dst=5

EnemyPuffyBubble: @ Graphic 66
	graphic BPP4, src=EnemyPuffyBubble_Tiles, size=3136, tile=768, rowsize=784
	palette src=EnemyPuffyBubble_Pal, size=32, dst=6

EnemyCrossbyne: @ Graphic 67
	graphic BPP4, src=EnemyCrossbyne_Tiles, size=2784, tile=512, rowsize=696
	palette src=EnemyCrossbyne_Pal, size=32, dst=4

OldResidentialFallRock: @ Graphic 68
	graphic BPP4, src=OldResidentialFallRock_Tiles, size=1024, tile=512, rowsize=256
	palette src=OldResidentialFallRock_Pal, size=32, dst=4

ExSkillIcon: @ Graphic 69
	graphic BPP4, src=ExSkillIcon_Tiles, size=4608, tile=864, rowsize=1152
	palette src=ExSkillIcon_Pal, size=64, dst=10

BeeServer: @ Graphic 70
	graphic LZ77|BPP4, src=BeeServer_Tiles, size=3584, tile=512, rowsize=1568
	palette src=BeeServer_Pal, size=32, dst=4

EnemyMellnet: @ Graphic 71
	graphic BPP4, src=EnemyMellnet_Tiles, size=1024, tile=708, rowsize=256
	palette src=EnemyMellnet_Pal, size=96, dst=5

Object72: @ Graphic 72
	graphic BPP4, src=Object72_Tiles, size=256, tile=512, rowsize=64
	palette src=Object72_Pal, size=32, dst=4

AnubisRod: @ Graphic 73
	graphic LZ77|BPP4, src=AnubisRod_Tiles, size=436, tile=640, rowsize=160
	palette src=AnubisRod_Pal, size=32, dst=5

AnubisSand: @ Graphic 74
	graphic LZ77|BPP4, src=AnubisSand_Tiles, size=1692, tile=660, rowsize=736
	palette src=AnubisSand_Pal, size=32, dst=6

AnubisCoffin: @ Graphic 75
	graphic BPP4, src=AnubisCoffin_Tiles, size=2560, tile=752, rowsize=640
	palette src=AnubisCoffin_Pal, size=32, dst=7

EnemyPantheonZombie: @ Graphic 76
	graphic BPP4, src=EnemyPantheonZombie_Tiles, size=6656, tile=752, rowsize=1664
	palette src=EnemyPantheonZombie_Pal, size=32, dst=7

PantheonAquaModBody: @ Graphic 77
	graphic LZ77|BPP4, src=PantheonAquaModBody_Tiles, size=1932, tile=608, rowsize=880
	palette src=PantheonAquaModBody_Pal, size=32, dst=6

PantheonAquaModProjectile: @ Graphic 78
	graphic LZ77|BPP4, src=PantheonAquaModProjectile_Tiles, size=1328, tile=718, rowsize=608
	palette src=PantheonAquaModProjectile_Pal, size=32, dst=7

PantheonAquaModRock: @ Graphic 79
	graphic LZ77|BPP4, src=PantheonAquaModRock_Tiles, size=736, tile=794, rowsize=240
	palette src=PantheonAquaModRock_Pal, size=32, dst=8

Object80: @ Graphic 80
	graphic LZ77|BPP4, src=Object80_Tiles, size=464, tile=824, rowsize=128
	palette src=Object80_Pal, size=32, dst=9

MotherElf81: @ Graphic 81
	graphic BPP4, src=MotherElf81_Tiles, size=4064, tile=840, rowsize=1016
	palette src=MotherElf81_Pal, size=64, dst=6

MenuElfMenu: @ Graphic 82
	graphic LZ77|BPP4, src=MenuElfMenu_Tiles, size=1004, tile=879, rowsize=656
	palette src=MenuElfMenu_Pal, size=64, dst=8

MenuElfMenuIcon: @ Graphic 83
	graphic LZ77|BPP4, src=MenuElfMenuIcon_Tiles, size=1264, tile=961, rowsize=504
	palette src=MenuElfMenuIcon_Pal, size=32, dst=10

LocomoIfBody: @ Graphic 84
	graphic LZ77|BPP4, src=LocomoIfBody_Tiles, size=2580, tile=592, rowsize=1200
	palette src=LocomoIfBody_Pal, size=32, dst=5

LocomoIfPlatform: @ Graphic 85
	graphic LZ77|BPP4, src=LocomoIfPlatform_Tiles, size=472, tile=742, rowsize=200
	palette src=LocomoIfPlatform_Pal, size=32, dst=6

LocomoIfFlame: @ Graphic 86
	graphic LZ77|BPP4, src=LocomoIfFlame_Tiles, size=1176, tile=767, rowsize=512
	palette src=LocomoIfFlame_Pal, size=32, dst=7

LocomoIfChill: @ Graphic 87
	graphic LZ77|BPP4, src=LocomoIfChill_Tiles, size=772, tile=831, rowsize=408
	palette src=LocomoIfChill_Pal, size=32, dst=8

LocomoIfIce: @ Graphic 88
	graphic BPP4, src=LocomoIfIce_Tiles, size=1664, tile=895, rowsize=416
	palette src=LocomoIfIce_Pal, size=32, dst=9

GlacierleHand: @ Graphic 89
	graphic LZ77|BPP4, src=GlacierleHand_Tiles, size=2288, tile=768, rowsize=816
	palette src=GlacierleHand_Pal, size=32, dst=4

GlacierleIcicle: @ Graphic 90
	graphic BPP4, src=GlacierleIcicle_Tiles, size=1152, tile=896, rowsize=288
	palette src=GlacierleIcicle_Pal, size=32, dst=5

CopyXFireShot: @ Graphic 91
	graphic LZ77|BPP4, src=CopyXFireShot_Tiles, size=3280, tile=576, rowsize=1272
	palette src=CopyXFireShot_Pal, size=32, dst=5

CopyXElecShot: @ Graphic 92
	graphic LZ77|BPP4, src=CopyXElecShot_Tiles, size=1544, tile=735, rowsize=584
	palette src=CopyXElecShot_Pal, size=32, dst=5

CopyXNormalShot: @ Graphic 93
	graphic LZ77|BPP4, src=CopyXNormalShot_Tiles, size=1432, tile=808, rowsize=640
	palette src=CopyXNormalShot_Pal, size=32, dst=6

CopyXSlidingSpark: @ Graphic 94
	graphic LZ77|BPP4, src=CopyXSlidingSpark_Tiles, size=380, tile=888, rowsize=280
	palette src=CopyXSlidingSpark_Pal, size=32, dst=6

CopyXChargeEffect: @ Graphic 95
	graphic LZ77|BPP4, src=CopyXChargeEffect_Tiles, size=300, tile=923, rowsize=152
	palette src=CopyXChargeEffect_Pal, size=32, dst=5

CopyXReflectLaser: @ Graphic 96
	graphic LZ77|BPP4, src=CopyXReflectLaser_Tiles, size=1028, tile=942, rowsize=512
	palette src=CopyXReflectLaser_Pal, size=32, dst=7

CopyX97: @ Graphic 97
	graphic LZ77|BPP4, src=CopyX97_Tiles, size=304, tile=1006, rowsize=128
	palette src=CopyX97_Pal, size=32, dst=8

BlizzackIce: @ Graphic 98
	graphic LZ77|BPP4, src=BlizzackIce_Tiles, size=3032, tile=576, rowsize=1008
	palette src=BlizzackIce_Pal, size=32, dst=5

BlizzackChill: @ Graphic 99
	graphic LZ77|BPP4, src=BlizzackChill_Tiles, size=1468, tile=702, rowsize=864
	palette src=BlizzackChill_Pal, size=32, dst=6

BlizzackShoulder: @ Graphic 100
	graphic LZ77|BPP4, src=BlizzackShoulder_Tiles, size=960, tile=810, rowsize=480
	palette src=BlizzackShoulder_Pal, size=32, dst=7

Omega1wSword: @ Graphic 101
	graphic LZ77|BPP4, src=Omega1wSword_Tiles, size=4492, tile=826, rowsize=1864
	palette src=Omega1wSword_Pal, size=32, dst=8

EnemyEyeCannon: @ Graphic 102
	graphic BPP4, src=EnemyEyeCannon_Tiles, size=1536, tile=512, rowsize=384
	palette src=EnemyEyeCannon_Pal, size=32, dst=4

EnemyGallisni: @ Graphic 103
	graphic BPP4, src=EnemyGallisni_Tiles, size=4256, tile=512, rowsize=1064
	palette src=EnemyGallisni_Pal, size=32, dst=4

EnemyCapsuleCannon: @ Graphic 104
	graphic BPP4, src=EnemyCapsuleCannon_Tiles, size=1344, tile=512, rowsize=336
	palette src=EnemyCapsuleCannon_Pal, size=64, dst=4

EnemyPantheonBomber: @ Graphic 105
	graphic BPP4, src=EnemyPantheonBomber_Tiles, size=3040, tile=512, rowsize=760
	palette src=EnemyPantheonBomber_Pal, size=32, dst=4

HanumachineObj: @ Graphic 106
	graphic LZ77|BPP4, src=HanumachineObj_Tiles, size=2412, tile=640, rowsize=1136
	palette src=HanumachineObj_Pal, size=32, dst=5

EnemyMothjiro: @ Graphic 107
	graphic BPP4, src=EnemyMothjiro_Tiles, size=1536, tile=512, rowsize=384
	palette src=EnemyMothjiro_Pal, size=32, dst=4

SubArcadiaPlatform: @ Graphic 108
	graphic BPP4, src=SubArcadiaPlatform_Tiles, size=1280, tile=512, rowsize=320
	palette src=SubArcadiaPlatform_Pal, size=32, dst=4

EnemyPantheonBase: @ Graphic 109
	graphic BPP4, src=EnemyPantheonBase_Tiles, size=3040, tile=512, rowsize=760
	palette src=EnemyPantheonBase_Pal, size=32, dst=4

EnemyCarrybeeG: @ Graphic 110
	graphic BPP4, src=EnemyCarrybeeG_Tiles, size=6400, tile=512, rowsize=1600
	palette src=EnemyCarrybeeG_Pal, size=32, dst=4

Rocket: @ Graphic 111
	graphic BPP4, src=Rocket_Tiles, size=512, tile=800, rowsize=128
	palette src=Rocket_Pal, size=32, dst=5

AnatreCube: @ Graphic 112
	graphic BPP4, src=AnatreCube_Tiles, size=1632, tile=800, rowsize=408
	palette src=AnatreCube_Pal, size=32, dst=5

EnemyGeneratorCannon: @ Graphic 113
	graphic BPP4, src=EnemyGeneratorCannon_Tiles, size=1504, tile=512, rowsize=376
	palette src=EnemyGeneratorCannon_Pal, size=32, dst=4

EnemyKeaton: @ Graphic 114
	graphic BPP4, src=EnemyKeaton_Tiles, size=1632, tile=560, rowsize=408
	palette src=EnemyKeaton_Pal, size=32, dst=5

ResistanceBaseElevatorDefault: @ Graphic 115
	graphic BPP4, src=ResistanceBaseElevatorDefault_Tiles, size=2560, tile=560, rowsize=640
	palette src=ResistanceBaseElevatorDefault_Pal, size=32, dst=5

Deathlock: @ Graphic 116, 0x085d8208
	graphic BPP4, src=Deathlock_Tiles, size=3040, tile=512, rowsize=760
	palette src=Deathlock_Pal, size=32, dst=4

EnemyClaveker: @ Graphic 117
	graphic BPP4, src=EnemyClaveker_Tiles, size=1568, tile=512, rowsize=392
	palette src=EnemyClaveker_Pal, size=32, dst=4

LeverSwitchRed: @ Graphic 118
	graphic BPP4, src=LeverSwitchRed_Tiles, size=1120, tile=624, rowsize=280
	palette src=LeverSwitchRed_Pal, size=32, dst=5

EnemySeimeran: @ Graphic 119
	graphic BPP4, src=EnemySeimeran_Tiles, size=2048, tile=512, rowsize=512
	palette src=EnemySeimeran_Pal, size=32, dst=4

Door2dGrayHorizontal: @ Graphic 120
	graphic BPP4, src=Door2dGrayHorizontal_Tiles, size=992, tile=480, rowsize=248
	palette src=Door2dGrayHorizontal_Pal, size=32, dst=10

EnemyTurtloidS: @ Graphic 121
	graphic BPP4, src=EnemyTurtloidS_Tiles, size=5408, tile=512, rowsize=1352
	palette src=EnemyTurtloidS_Pal, size=32, dst=4

Door2dGrayVertical: @ Graphic 122
	graphic BPP4, src=Door2dGrayVertical_Tiles, size=960, tile=480, rowsize=240
	palette src=Door2dGrayVertical_Pal, size=32, dst=10

Teleportal: @ Graphic 123
	graphic BPP4, src=Teleportal_Tiles, size=2656, tile=512, rowsize=664
	palette src=Teleportal_Pal, size=32, dst=9

AreaX2Platform: @ Graphic 124
	graphic BPP4, src=AreaX2Platform_Tiles, size=1120, tile=512, rowsize=280
	palette src=AreaX2Platform_Pal, size=32, dst=9

WeilLaboPlatform: @ Graphic 125
	graphic BPP4, src=WeilLaboPlatform_Tiles, size=1920, tile=512, rowsize=480
	palette src=WeilLaboPlatform_Pal, size=96, dst=9

EnemyPetatria: @ Graphic 126
	graphic BPP4, src=EnemyPetatria_Tiles, size=2560, tile=512, rowsize=640
	palette src=EnemyPetatria_Pal, size=32, dst=4

DisabledDisk: @ Graphic 127
	graphic LZ77|BPP4, src=DisabledDisk_Tiles, size=244, tile=512, rowsize=96
	palette src=DisabledDisk_Pal, size=32, dst=5

Object128: @ Graphic 128
	graphic LZ77|BPP4, src=Object128_Tiles, size=2928, tile=656, rowsize=1832
	palette src=Object128_Pal, size=32, dst=6

Subtank2: @ Graphic 129
	graphic LZ77|BPP4, src=Subtank2_Tiles, size=900, tile=737, rowsize=480
	palette src=Subtank2_Pal, size=32, dst=7

PrologueMob: @ Graphic 130
	graphic LZ77|BPP4, src=PrologueMob_Tiles, size=1452, tile=737, rowsize=432
	palette src=PrologueMob_Pal, size=32, dst=6

PrologueCutsceneMob: @ Graphic 131
	graphic LZ77|BPP4, src=PrologueCutsceneMob_Tiles, size=3128, tile=576, rowsize=1280
	palette src=PrologueCutsceneMob_Pal, size=32, dst=7

PrologueCutsceneZero: @ Graphic 132
	graphic LZ77|BPP4, src=PrologueCutsceneZero_Tiles, size=2108, tile=736, rowsize=824
	palette src=PrologueCutsceneZero_Pal, size=32, dst=8

PrologueCutsceneCiel: @ Graphic 133
	graphic LZ77|BPP4, src=PrologueCutsceneCiel_Tiles, size=2676, tile=859, rowsize=944
	palette src=PrologueCutsceneCiel_Pal, size=32, dst=9

PhantomNinjaStar: @ Graphic 134
	graphic LZ77|BPP4, src=PhantomNinjaStar_Tiles, size=1260, tile=576, rowsize=512
	palette src=PhantomNinjaStar_Pal, size=32, dst=5

Phantom135: @ Graphic 135
	graphic LZ77|BPP4, src=Phantom135_Tiles, size=1940, tile=640, rowsize=992
	palette src=Phantom135_Pal, size=32, dst=6

PhantomMakibishi: @ Graphic 136
	graphic LZ77|BPP4, src=PhantomMakibishi_Tiles, size=560, tile=764, rowsize=304
	palette src=PhantomMakibishi_Pal, size=32, dst=7

ResistanceBaseElevatorWood: @ Graphic 137
	graphic BPP4, src=ResistanceBaseElevatorWood_Tiles, size=2560, tile=560, rowsize=640
	palette src=ResistanceBaseElevatorWood_Pal, size=32, dst=5

ResistanceBaseElevatorMmx: @ Graphic 138
	graphic BPP4, src=ResistanceBaseElevatorMmx_Tiles, size=1312, tile=560, rowsize=328
	palette src=ResistanceBaseElevatorMmx_Pal, size=32, dst=5

EnergyFacilityBtn: @ Graphic 139
	graphic LZ77|BPP4, src=EnergyFacilityBtn_Tiles, size=1732, tile=512, rowsize=1832
	palette src=EnergyFacilityBtn_Pal, size=32, dst=4

ResistanceMob: @ Graphic 140
	graphic LZ77|BPP4, src=ResistanceMob_Tiles, size=2780, tile=656, rowsize=976
	palette src=ResistanceMob_Pal, size=32, dst=6

Dummy141: @ Graphic 141
	graphic src=EnemyShotloid_Tiles, size=0, tile=512, rowsize=0
	palette src=EnemyShotloid_Tiles, size=0, dst=7

EnemyShotloid: @ Graphic 142
	graphic BPP4, src=EnemyShotloid_Tiles, size=1344, tile=512, rowsize=336
	palette src=EnemyShotloid_Pal, size=32, dst=4

Dummy143: @ Graphic 143 (サイバーエルフのグラフィック用を動的に読み込むためのダミー)
	graphic src=ResistanceBaseCielComp0_Tiles, size=0, tile=512, rowsize=0
	palette src=ResistanceBaseCielComp0_Tiles, size=0, dst=4

ResistanceBaseCielComp0: @ Graphic 144
	graphic LZ77|BPP4, src=ResistanceBaseCielComp0_Tiles, size=616, tile=512, rowsize=304
	palette src=ResistanceBaseCielComp0_Pal, size=32, dst=4

ResistanceBaseCielComp1: @ Graphic 145
	graphic LZ77|BPP4, src=ResistanceBaseCielComp1_Tiles, size=724, tile=512, rowsize=320
	palette src=ResistanceBaseCielComp1_Pal, size=32, dst=4

ResistanceBaseCielComp2: @ Graphic 146
	graphic LZ77|BPP4, src=ResistanceBaseCielComp2_Tiles, size=924, tile=512, rowsize=424
	palette src=ResistanceBaseCielComp2_Pal, size=32, dst=4

ResistanceBaseCielComp3: @ Graphic 147
	graphic LZ77|BPP4, src=ResistanceBaseCielComp3_Tiles, size=696, tile=512, rowsize=424
	palette src=ResistanceBaseCielComp3_Pal, size=32, dst=4

ResistanceBaseCielComp4: @ Graphic 148
	graphic LZ77|BPP4, src=ResistanceBaseCielComp4_Tiles, size=792, tile=512, rowsize=320
	palette src=ResistanceBaseCielComp4_Pal, size=32, dst=4

LogoMegaman: @ Graphic 149
	graphic LZ77|BPP4, src=LogoMegaman_Tiles, size=2232, tile=0, rowsize=896
	palette src=LogoMegaman_Pal, size=32, dst=2

LogoZ: @ Graphic 150
	graphic LZ77|BPP4, src=LogoZ_Tiles, size=2628, tile=512, rowsize=1064
	palette src=LogoZ_Pal, size=32, dst=3

MissilePlatform: @ Graphic 151
	graphic BPP4, src=MissilePlatform_Tiles, size=544, tile=512, rowsize=136
	palette src=MissilePlatform_Pal, size=32, dst=4

MotherElf152: @ Graphic 152
	graphic BPP4, src=MotherElf152_Tiles, size=4064, tile=512, rowsize=1016
	palette src=MotherElf152_Pal, size=64, dst=4

VolcanoCoffin: @ Graphic 153
	graphic BPP4, src=VolcanoCoffin_Tiles, size=1632, tile=512, rowsize=408
	palette src=VolcanoCoffin_Pal, size=32, dst=4

GiantElevatorPier: @ Graphic 154
	graphic BPP4, src=GiantElevatorPier_Tiles, size=768, tile=512, rowsize=192
	palette src=GiantElevatorPier_Pal, size=32, dst=4

GiantElevatorPlatform: @ Graphic 155
	graphic BPP4, src=GiantElevatorPlatform_Tiles, size=1024, tile=640, rowsize=256
	palette src=GiantElevatorPlatform_Pal, size=32, dst=5

Object156: @ Graphic 156
	graphic BPP4, src=Object156_Tiles, size=384, tile=768, rowsize=96
	palette src=Object156_Pal, size=32, dst=6

Smoke157: @ Graphic 157
	graphic BPP4, src=Smoke157_Tiles, size=1024, tile=512, rowsize=256
	palette src=Smoke157_Pal, size=32, dst=4

MinigameZero: @ Graphic 158
	graphic LZ77|BPP4, src=MinigameZero_Tiles, size=136, tile=512, rowsize=32
	palette src=MinigameZero_Pal, size=32, dst=4

MinigameCopyX: @ Graphic 159
	graphic LZ77|BPP4, src=MinigameCopyX_Tiles, size=140, tile=512, rowsize=32
	palette src=MinigameCopyX_Pal, size=32, dst=4

MinigamePhantomIcon: @ Graphic 160
	graphic LZ77|BPP4, src=MinigamePhantomIcon_Tiles, size=132, tile=640, rowsize=32
	palette src=MinigamePhantomIcon_Pal, size=32, dst=6

MinigameHarpuia: @ Graphic 161
	graphic LZ77|BPP4, src=MinigameHarpuia_Tiles, size=144, tile=512, rowsize=32
	palette src=MinigameHarpuia_Pal, size=32, dst=4

ResistanceBasePaintingMmbn: @ Graphic 162
	graphic BPP4, src=ResistanceBasePaintingMmbn_Tiles, size=384, tile=512, rowsize=96
	palette src=ResistanceBasePaintingMmbn_Pal, size=32, dst=4

ResistanceBaseGraffitiZero1: @ Graphic 163
	graphic BPP4, src=ResistanceBaseGraffitiZero1_Tiles, size=960, tile=512, rowsize=240
	palette src=ResistanceBaseGraffitiZero1_Pal, size=32, dst=4

ResistanceBaseGraffitiCiel: @ Graphic 164
	graphic BPP4, src=ResistanceBaseGraffitiCiel_Tiles, size=608, tile=512, rowsize=152
	palette src=ResistanceBaseGraffitiCiel_Pal, size=32, dst=4

ResistanceBaseGraffitiZero2: @ Graphic 165
	graphic BPP4, src=ResistanceBaseGraffitiZero2_Tiles, size=576, tile=512, rowsize=144
	palette src=ResistanceBaseGraffitiZero2_Pal, size=32, dst=4

ResistanceBasePaintingCiel: @ Graphic 166
	graphic BPP4, src=ResistanceBasePaintingCiel_Tiles, size=576, tile=512, rowsize=144
	palette src=ResistanceBasePaintingCiel_Pal, size=32, dst=4

LifeEnergyDefault: @ Graphic 167
	graphic LZ77|BPP4, src=LifeEnergyDefault_Tiles, size=404, tile=442, rowsize=128
	palette src=LifeEnergyDefault_Pal, size=32, dst=11

LifeEnergyX: @ Graphic 168
	graphic LZ77|BPP4, src=LifeEnergyX_Tiles, size=396, tile=442, rowsize=128
	palette src=LifeEnergyX_Pal, size=32, dst=11

LifeEnergyTank: @ Graphic 169
	graphic LZ77|BPP4, src=LifeEnergyTank_Tiles, size=424, tile=442, rowsize=128
	palette src=LifeEnergyTank_Pal, size=32, dst=11

EcrystalDefault: @ Graphic 170
	graphic LZ77|BPP4, src=EcrystalDefault_Tiles, size=228, tile=458, rowsize=88
	palette src=EcrystalDefault_Pal, size=32, dst=11

EcrystalBall: @ Graphic 171
	graphic LZ77|BPP4, src=EcrystalBall_Tiles, size=164, tile=458, rowsize=88
	palette src=EcrystalBall_Pal, size=32, dst=11

EcrystalGreen: @ Graphic 172
	graphic LZ77|BPP4, src=EcrystalGreen_Tiles, size=216, tile=458, rowsize=88
	palette src=EcrystalGreen_Pal, size=32, dst=11

ExlifeDefault: @ Graphic 173
	graphic LZ77|BPP4, src=ExlifeDefault_Tiles, size=108, tile=469, rowsize=32
	palette src=ExlifeDefault_Pal, size=32, dst=11

ExlifeBlue: @ Graphic 174
	graphic LZ77|BPP4, src=ExlifeBlue_Tiles, size=100, tile=469, rowsize=32
	palette src=ExlifeBlue_Pal, size=32, dst=11

ExlifeGreen: @ Graphic 175
	graphic LZ77|BPP4, src=ExlifeGreen_Tiles, size=116, tile=469, rowsize=32
	palette src=ExlifeGreen_Pal, size=32, dst=11

ResultDiskDefault: @ Graphic 176
	graphic LZ77|BPP4, src=ResultDiskDefault_Tiles, size=136, tile=473, rowsize=40
	palette src=ResultDiskDefault_Pal, size=32, dst=11

ResultDiskBlue: @ Graphic 177
	graphic LZ77|BPP4, src=ResultDiskBlue_Tiles, size=148, tile=473, rowsize=40
	palette src=ResultDiskBlue_Pal, size=32, dst=11

ResultDiskRed: @ Graphic 178
	graphic LZ77|BPP4, src=ResultDiskRed_Tiles, size=124, tile=473, rowsize=40
	palette src=ResultDiskRed_Pal, size=32, dst=11

Object179: @ Graphic 179
	graphic LZ77|BPP4|NO_PAL, src=Object179_Tiles, size=24, tile=796, rowsize=8
	palette src=Object179_Pal, size=0, dst=5

OceanChildreShip: @ Graphic 180
	graphic BPP4, src=OceanChildreShip_Tiles, size=3616, tile=512, rowsize=904
	palette src=OceanChildreShip_Pal, size=32, dst=4

OceanSeaLevelButton: @ Graphic 181
	graphic BPP4, src=OceanSeaLevelButton_Tiles, size=384, tile=512, rowsize=96
	palette src=OceanSeaLevelButton_Pal, size=32, dst=4

Ocean182: @ Graphic 182
	graphic BPP4, src=Ocean182_Tiles, size=928, tile=512, rowsize=232
	palette src=Ocean182_Pal, size=32, dst=4

OceanChildreShipSonicWave: @ Graphic 183
	graphic BPP4|NO_PAL, src=OceanChildreShipSonicWave_Tiles, size=256, tile=512, rowsize=64
	palette src=OceanChildreShipSonicWave_Pal, size=0, dst=14

X: @ Graphic 184
	graphic BPP4, src=X_Tiles, size=3936, tile=512, rowsize=984
	palette src=X_Pal, size=32, dst=4

OmegaZxFloatingRock: @ Graphic 185
	graphic LZ77|BPP4, src=OmegaZxFloatingRock_Tiles, size=612, tile=512, rowsize=248
	palette src=OmegaZxFloatingRock_Pal, size=32, dst=9

Object186: @ Graphic 186
	graphic LZ77|BPP4, src=Object186_Tiles, size=1412, tile=512, rowsize=408
	palette src=Object186_Pal, size=32, dst=4

ResistanceAlouette: @ Graphic 187
	graphic BPP4, src=ResistanceAlouette_Tiles, size=1824, tile=512, rowsize=456
	palette src=ResistanceAlouette_Pal, size=96, dst=4

ResistanceKiss: @ Graphic 188
	graphic LZ77|BPP4, src=ResistanceKiss_Tiles, size=388, tile=512, rowsize=104
	palette src=ResistanceKiss_Pal, size=32, dst=4

ResistanceFaucon: @ Graphic 189
	graphic LZ77|BPP4, src=ResistanceFaucon_Tiles, size=560, tile=512, rowsize=160
	palette src=ResistanceFaucon_Pal, size=32, dst=4

ResistanceHirondelle: @ Graphic 190
	graphic LZ77|BPP4, src=ResistanceHirondelle_Tiles, size=368, tile=512, rowsize=96
	palette src=ResistanceHirondelle_Pal, size=32, dst=4

ResistanceAutruche: @ Graphic 191
	graphic LZ77|BPP4, src=ResistanceAutruche_Tiles, size=468, tile=512, rowsize=120
	palette src=ResistanceAutruche_Pal, size=32, dst=4

ResistanceRocinolle: @ Graphic 192
	graphic LZ77|BPP4, src=ResistanceRocinolle_Tiles, size=360, tile=512, rowsize=88
	palette src=ResistanceRocinolle_Pal, size=32, dst=4

ResistanceDoigt: @ Graphic 193
	graphic LZ77|BPP4, src=ResistanceDoigt_Tiles, size=448, tile=512, rowsize=120
	palette src=ResistanceDoigt_Pal, size=32, dst=4

ResistanceCerveau: @ Graphic 194
	graphic LZ77|BPP4, src=ResistanceCerveau_Tiles, size=1524, tile=512, rowsize=512
	palette src=ResistanceCerveau_Pal, size=32, dst=4

ResistanceHibou: @ Graphic 195
	graphic LZ77|BPP4, src=ResistanceHibou_Tiles, size=1044, tile=512, rowsize=328
	palette src=ResistanceHibou_Pal, size=32, dst=4

ResistanceAndrew: @ Graphic 196
	graphic LZ77|BPP4, src=ResistanceAndrew_Tiles, size=980, tile=512, rowsize=320
	palette src=ResistanceAndrew_Pal, size=32, dst=4

ResistanceMenart: @ Graphic 197
	graphic LZ77|BPP4, src=ResistanceMenart_Tiles, size=348, tile=512, rowsize=96
	palette src=ResistanceMenart_Pal, size=32, dst=4

ResistancePerroquiet: @ Graphic 198
	graphic LZ77|BPP4, src=ResistancePerroquiet_Tiles, size=540, tile=512, rowsize=192
	palette src=ResistancePerroquiet_Pal, size=32, dst=4

ResistancePic: @ Graphic 199
	graphic LZ77|BPP4, src=ResistancePic_Tiles, size=400, tile=512, rowsize=104
	palette src=ResistancePic_Pal, size=32, dst=4

Smoke: @ Graphic 200
	graphic BPP4, src=Smoke_Tiles, size=1280, tile=512, rowsize=320
	palette src=Smoke_Pal, size=32, dst=4

ResistanceOperator: @ Graphic 201
	graphic LZ77|BPP4, src=ResistanceOperator_Tiles, size=412, tile=544, rowsize=168
	palette src=ResistanceOperator_Pal, size=32, dst=5

ResistanceBase202: @ Graphic 202
	graphic LZ77|BPP4, src=ResistanceBase202_Tiles, size=408, tile=565, rowsize=192
	palette src=ResistanceBase202_Pal, size=32, dst=6

Iceblock: @ Graphic 203
	graphic BPP4, src=Iceblock_Tiles, size=2048, tile=512, rowsize=512
	palette src=Iceblock_Pal, size=32, dst=4

ResistanceBase204: @ Graphic 204
	graphic LZ77|BPP4, src=ResistanceBase204_Tiles, size=156, tile=996, rowsize=144
	palette src=ResistanceBase204_Pal, size=32, dst=7

MissionMugshotFirst4: @ Graphic 205
	graphic LZ77|BPP4, src=MissionMugshotFirst4_Tiles, size=3664, tile=740, rowsize=2048
	palette src=MissionMugshotFirst4_Pal, size=128, dst=8

MissionMugshotMiddle4: @ Graphic 206
	graphic LZ77|BPP4, src=MissionMugshotMiddle4_Tiles, size=3840, tile=740, rowsize=2048
	palette src=MissionMugshotMiddle4_Pal, size=128, dst=8

MissionMugshotDone: @ Graphic 207
	graphic LZ77|BPP4, src=MissionMugshotDone_Tiles, size=396, tile=676, rowsize=512
	palette src=MissionMugshotDone_Pal, size=32, dst=7

MissionMugshotLater4: @ Graphic 208
	graphic LZ77|BPP4, src=MissionMugshotLater4_Tiles, size=3632, tile=740, rowsize=2048
	palette src=MissionMugshotLater4_Pal, size=128, dst=8

Number: @ Graphic 209
	graphic BPP4|NO_PAL, src=Number_Tiles, size=320, tile=368, rowsize=80
	palette src=Number_Pal, size=0, dst=15

LeverSwitchYellow: @ Graphic 210
	graphic BPP4, src=LeverSwitchYellow_Tiles, size=864, tile=512, rowsize=216
	palette src=LeverSwitchYellow_Pal, size=32, dst=4

MenuBorder: @ Graphic 211
	graphic BPP4, src=MenuBorder_Tiles, size=32, tile=512, rowsize=8
	palette src=MenuBorder_Pal, size=32, dst=4

EnemyPantheonFist: @ Graphic 212
	graphic BPP4, src=EnemyPantheonFist_Tiles, size=4224, tile=512, rowsize=1056
	palette src=EnemyPantheonFist_Pal, size=32, dst=4

EnemyCattatank: @ Graphic 213
	graphic BPP4, src=EnemyCattatank_Tiles, size=2400, tile=512, rowsize=600
	palette src=EnemyCattatank_Pal, size=32, dst=4

EnemySpearook: @ Graphic 214
	graphic BPP4, src=EnemySpearook_Tiles, size=5280, tile=512, rowsize=1320
	palette src=EnemySpearook_Pal, size=32, dst=4

Object215: @ Graphic 215
	graphic BPP4, src=Object215_Tiles, size=864, tile=768, rowsize=216
	palette src=Object215_Pal, size=32, dst=5

ResistanceBaseCat216: @ Graphic 216
	graphic BPP4, src=ResistanceBaseCat216_Tiles, size=896, tile=512, rowsize=224
	palette src=ResistanceBaseCat216_Pal, size=96, dst=4

ResistanceBaseCat217: @ Graphic 217
	graphic BPP4, src=ResistanceBaseCat217_Tiles, size=544, tile=512, rowsize=136
	palette src=ResistanceBaseCat217_Pal, size=96, dst=4

ResistanceBaseSeagull: @ Graphic 218
	graphic BPP4, src=ResistanceBaseSeagull_Tiles, size=1504, tile=512, rowsize=376
	palette src=ResistanceBaseSeagull_Pal, size=32, dst=4

EnemyShellcrawler: @ Graphic 219
	graphic BPP4, src=EnemyShellcrawler_Tiles, size=4064, tile=512, rowsize=1016
	palette src=EnemyShellcrawler_Pal, size=32, dst=4

EnemyCannonHopper: @ Graphic 220
	graphic BPP4, src=EnemyCannonHopper_Tiles, size=1792, tile=512, rowsize=448
	palette src=EnemyCannonHopper_Pal, size=32, dst=4

EnemyMettaur: @ Graphic 221
	graphic BPP4, src=EnemyMettaur_Tiles, size=3008, tile=512, rowsize=752
	palette src=EnemyMettaur_Pal, size=32, dst=4

StructuralSteel: @ Graphic 222
	graphic BPP4, src=StructuralSteel_Tiles, size=1792, tile=512, rowsize=448
	palette src=StructuralSteel_Pal, size=32, dst=4

LightSwitch: @ Graphic 223
	graphic BPP4, src=LightSwitch_Tiles, size=672, tile=512, rowsize=168
	palette src=LightSwitch_Pal, size=32, dst=4

Rubble: @ Graphic 224
	graphic BPP4, src=Rubble_Tiles, size=704, tile=512, rowsize=176
	palette src=Rubble_Pal, size=32, dst=4

OmegaWhiteBody: @ Graphic 225
	graphic LZ77|BPP4, src=OmegaWhiteBody_Tiles, size=5096, tile=512, rowsize=1952
	palette src=OmegaWhiteBody_Pal, size=32, dst=4

ContainerCrashed0: @ Graphic 226
	graphic BPP4, src=ContainerCrashed0_Tiles, size=832, tile=380, rowsize=208
	palette src=ContainerCrashed0_Pal, size=32, dst=2

ContainerCrashed1: @ Graphic 227
	graphic BPP4, src=ContainerCrashed1_Tiles, size=832, tile=380, rowsize=208
	palette src=ContainerCrashed1_Pal, size=32, dst=2

ContainerCrashed2: @ Graphic 228
	graphic BPP4, src=ContainerCrashed2_Tiles, size=832, tile=380, rowsize=208
	palette src=ContainerCrashed2_Pal, size=32, dst=2

Subtank: @ Graphic 229
	graphic BPP4, src=Subtank_Tiles, size=192, tile=380, rowsize=48
	palette src=Subtank_Pal, size=32, dst=2

ResistanceBaseFlyingFish: @ Graphic 230
	graphic BPP4, src=ResistanceBaseFlyingFish_Tiles, size=608, tile=512, rowsize=152
	palette src=ResistanceBaseFlyingFish_Pal, size=32, dst=4

ResistanceBasePlant: @ Graphic 231
	graphic BPP4, src=ResistanceBasePlant_Tiles, size=448, tile=512, rowsize=112
	palette src=ResistanceBasePlant_Pal, size=32, dst=4

CielMinigame232: @ Graphic 232
	graphic LZ77|BPP4, src=CielMinigame232_Tiles, size=512, tile=512, rowsize=256
	palette src=CielMinigame232_Pal, size=32, dst=4

CielMinigame233: @ Graphic 233
	graphic LZ77|BPP4, src=CielMinigame233_Tiles, size=960, tile=556, rowsize=568
	palette src=CielMinigame233_Pal, size=160, dst=5

CielMinigame234: @ Graphic 234
	graphic LZ77|BPP4, src=CielMinigame234_Tiles, size=912, tile=628, rowsize=448
	palette src=CielMinigame234_Pal, size=32, dst=10

Object235: @ Graphic 235
	graphic BPP4|NO_PAL, src=Object235_Tiles, size=1024, tile=0, rowsize=256
	palette src=Object235_Pal, size=0, dst=14

Spark: @ Graphic 236
	graphic LZ77|BPP4|NO_PAL, src=Spark_Tiles, size=688, tile=968, rowsize=448
	palette src=Spark_Pal, size=0, dst=13

Rock237: @ Graphic 237
	graphic LZ77|BPP4, src=Rock237_Tiles, size=592, tile=912, rowsize=184
	palette src=Rock237_Pal, size=32, dst=7

Object238: @ Graphic 238
	graphic BPP4, src=Object238_Tiles, size=448, tile=362, rowsize=112
	palette src=Object238_Pal, size=32, dst=15

FishAngelFish: @ Graphic 239
	graphic LZ77|BPP4, src=FishAngelFish_Tiles, size=848, tile=768, rowsize=312
	palette src=FishAngelFish_Pal, size=32, dst=5

FishSeaBream: @ Graphic 240
	graphic LZ77|BPP4, src=FishSeaBream_Tiles, size=1176, tile=807, rowsize=392
	palette src=FishSeaBream_Pal, size=32, dst=6

FishCrab: @ Graphic 241
	graphic LZ77|BPP4, src=FishCrab_Tiles, size=384, tile=856, rowsize=160
	palette src=FishCrab_Pal, size=32, dst=7

FishSchool: @ Graphic 242
	graphic LZ77|BPP4, src=FishSchool_Tiles, size=412, tile=876, rowsize=256
	palette src=FishSchool_Pal, size=32, dst=8

Object243: @ Graphic 243
	graphic LZ77|BPP4, src=Object243_Tiles, size=248, tile=512, rowsize=96
	palette src=Object243_Pal, size=32, dst=7

CopyXMinigameSlot: @ Graphic 244
	graphic LZ77|BPP4, src=CopyXMinigameSlot_Tiles, size=536, tile=942, rowsize=376
	palette src=CopyXMinigameSlot_Pal, size=32, dst=6

BossHumanHellbat: @ Graphic 245
	graphic LZ77|BPP4, src=BossHumanHellbat_Tiles, size=628, tile=512, rowsize=216
	palette src=BossHumanHellbat_Pal, size=32, dst=4

BossHumanChildre: @ Graphic 246
	graphic LZ77|BPP4, src=BossHumanChildre_Tiles, size=352, tile=512, rowsize=88
	palette src=BossHumanChildre_Pal, size=32, dst=4

BossHumanBlazin: @ Graphic 247
	graphic LZ77|BPP4, src=BossHumanBlazin_Tiles, size=516, tile=512, rowsize=160
	palette src=BossHumanBlazin_Pal, size=32, dst=4

BossHumanDeathtanz: @ Graphic 248
	graphic LZ77|BPP4, src=BossHumanDeathtanz_Tiles, size=740, tile=512, rowsize=208
	palette src=BossHumanDeathtanz_Pal, size=32, dst=4

BossHumanGlacierle: @ Graphic 249
	graphic LZ77|BPP4, src=BossHumanGlacierle_Tiles, size=540, tile=512, rowsize=144
	palette src=BossHumanGlacierle_Pal, size=32, dst=4

BossHumanCubit: @ Graphic 250
	graphic LZ77|BPP4, src=BossHumanCubit_Tiles, size=512, tile=512, rowsize=160
	palette src=BossHumanCubit_Pal, size=32, dst=4

BossHumanTretista: @ Graphic 251
	graphic LZ77|BPP4, src=BossHumanTretista_Tiles, size=1012, tile=512, rowsize=328
	palette src=BossHumanTretista_Pal, size=32, dst=4

BossHumanVolteel: @ Graphic 252
	graphic LZ77|BPP4, src=BossHumanVolteel_Tiles, size=536, tile=512, rowsize=168
	palette src=BossHumanVolteel_Pal, size=32, dst=4

Object253: @ Graphic 253
	graphic BPP4, src=Object253_Tiles, size=288, tile=512, rowsize=72
	palette src=Object253_Pal, size=32, dst=4

CommonEffect_Tiles: .incbin "sprites/object/effects/sheet.4bpp.lz"
CommonEffect_Pal: .incbin "sprites/object/effects/effects.gbapal"

Object1_Tiles: .incbin "sprites/object/1/sheet.4bpp.lz"
Object1_Pal: .incbin "sprites/object/1/sheet.gbapal"

Lemon_Tiles: .incbin "sprites/object/lemon/sheet.4bpp.lz"
Lemon_Pal:

EmotionBubble_Tiles: .incbin "sprites/object/emotion_bubble/sheet.4bpp"
EmotionBubble_Pal:

ShotCounter_Tiles: .incbin "sprites/object/enemy/shotcounter/sheet.4bpp"
ShotCounter_Pal: .incbin "sprites/object/enemy/shotcounter/sheet.gbapal"

Gravel_Tiles: .incbin "sprites/object/gravel/sheet.4bpp.lz"
Gravel_Pal: .incbin "sprites/object/gravel/sheet.gbapal"

EnemyBatring_Tiles: .incbin "sprites/object/enemy/batring/sheet.4bpp"
EnemyBatring_Pal: .incbin "sprites/object/enemy/batring/sheet.gbapal"

EnemyGrandCannon_Tiles: .incbin "sprites/object/enemy/grand_cannon/sheet.4bpp"
EnemyGrandCannon_Pal: .incbin "sprites/object/enemy/grand_cannon/sheet.gbapal"

EnemyPillarCannon_Tiles: .incbin "sprites/object/enemy/pillar_cannon/sheet.4bpp"
EnemyPillarCannon_Pal: .incbin "sprites/object/enemy/pillar_cannon/sheet.gbapal"

OmegaWhiteHand_Tiles: .incbin "sprites/object/omega_white/hand/sheet.4bpp.lz"
OmegaWhiteHand_Pal: .incbin "sprites/object/omega_white/hand/sheet.gbapal"

OmegaWhiteRing_Tiles: .incbin "sprites/object/omega_white/ring/sheet.4bpp.lz"
OmegaWhiteRing_Pal: .incbin "sprites/object/omega_white/ring/sheet.gbapal"

OmegaWhiteRecover_Tiles: .incbin "sprites/object/omega_white/recover/sheet.4bpp.lz"
OmegaWhiteRecover_Pal: .incbin "sprites/object/omega_white/recover/sheet.gbapal"

OmegaWhiteRubble_Tiles: .incbin "sprites/object/omega_white/rubble/sheet.4bpp"
OmegaWhiteRubble_Pal: .incbin "sprites/object/omega_white/rubble/sheet.gbapal"

EnemyShrimpolin_Tiles: .incbin "sprites/object/enemy/shrimpolin/sheet.4bpp"
EnemyShrimpolin_Pal: .incbin "sprites/object/enemy/shrimpolin/shrimpolin.gbapal"

MenuChipIcon_Tiles: .incbin "sprites/object/menu/chip_icon/sheet.4bpp.lz"
MenuChipIcon_Pal: .incbin "sprites/object/menu/chip_icon/chip_icon.gbapal"

MenuMainMenu_Tiles: .incbin "sprites/object/menu/main_menu/sheet.4bpp.lz"
MenuMainMenu_Pal: .incbin "sprites/object/menu/main_menu/sheet.gbapal"

EnemyIcebonIcebon_Tiles: .incbin "sprites/object/enemy/icebon/icebon/sheet.4bpp"
EnemyIcebonIcebon_Pal: .incbin "sprites/object/enemy/icebon/icebon/sheet.gbapal"

EnemyIcebonIce_Tiles: .incbin "sprites/object/enemy/icebon/ice/sheet.4bpp"
EnemyIcebonIce_Pal: .incbin "sprites/object/enemy/icebon/ice/sheet.gbapal"

Door2dBlue_Tiles: .incbin "sprites/object/door_2d/blue/sheet.4bpp"
Door2dBlue_Pal: .incbin "sprites/object/door_2d/blue/sheet.gbapal"

EnemyPantheonHunter_Tiles: .incbin "sprites/object/enemy/pantheon_hunter/sheet.4bpp"
EnemyPantheonHunter_Pal: .incbin "sprites/object/enemy/pantheon_hunter/sheet.gbapal"

EnemyPantheonGuardian_Tiles: .incbin "sprites/object/enemy/pantheon_guardian/sheet.4bpp"
EnemyPantheonGuardian_Pal: .incbin "sprites/object/enemy/pantheon_guardian/sheet.gbapal"

EnemyTopGabyoall_Tiles: .incbin "sprites/object/enemy/top_gabyoall/sheet.4bpp"
EnemyTopGabyoall_Pal: .incbin "sprites/object/enemy/top_gabyoall/sheet.gbapal"

EnemyFlopper_Tiles: .incbin "sprites/object/enemy/flopper/sheet.4bpp"
EnemyFlopper_Pal: .incbin "sprites/object/enemy/flopper/sheet.gbapal"

EnemyGyroCannon_Tiles: .incbin "sprites/object/enemy/gyro_cannon/sheet.4bpp"
EnemyGyroCannon_Pal: .incbin "sprites/object/enemy/gyro_cannon/sheet.gbapal"

EnemySharksealX_Tiles: .incbin "sprites/object/enemy/sharkseal_x/sheet.4bpp"
EnemySharksealX_Pal: .incbin "sprites/object/enemy/sharkseal_x/sharkseal_x.gbapal"

EnemyLamplort_Tiles: .incbin "sprites/object/enemy/lamplort/sheet.4bpp"
EnemyLamplort_Pal: .incbin "sprites/object/enemy/lamplort/sheet.gbapal"

ElementEffectThunder_Tiles: .incbin "sprites/object/element_effect/thunder/sheet.4bpp.lz"
ElementEffectThunder_Pal:

ElementEffectFlame_Tiles: .incbin "sprites/object/element_effect/flame/sheet.4bpp.lz"
ElementEffectFlame_Pal:

ElementEffectIce_Tiles: .incbin "sprites/object/element_effect/ice/sheet.4bpp.lz"
ElementEffectIce_Pal:

EnemyLemmingles_Tiles: .incbin "sprites/object/enemy/lemmingles/sheet.4bpp"
EnemyLemmingles_Pal: .incbin "sprites/object/enemy/lemmingles/sheet.gbapal"

EnemyLemminglesNest_Tiles: .incbin "sprites/object/enemy/lemmingles_nest/sheet.4bpp"
EnemyLemminglesNest_Pal: .incbin "sprites/object/enemy/lemmingles_nest/sheet.gbapal"

VolcanoBomb_Tiles: .incbin "sprites/object/volcano/bomb/sheet.4bpp"
VolcanoBomb_Pal: .incbin "sprites/object/volcano/bomb/sheet.gbapal"

Object32_Tiles: .incbin "sprites/object/32/sheet.4bpp"
Object32_Pal: .incbin "sprites/object/32/sheet.gbapal"

FefnirFireball_Tiles: .incbin "sprites/object/fefnir_fireball/sheet.4bpp.lz"
FefnirFireball_Pal: .incbin "sprites/object/fefnir_fireball/sheet.gbapal"

EnemyCarryarm_Tiles: .incbin "sprites/object/enemy/carryarm/sheet.4bpp.lz"
EnemyCarryarm_Pal: .incbin "sprites/object/enemy/carryarm/sheet.gbapal"

ContainerContainer_Tiles: .incbin "sprites/object/container/container/sheet.4bpp.lz"
ContainerContainer_Pal: .incbin "sprites/object/container/container/sheet.gbapal"

Childre36_Tiles: .incbin "sprites/object/childre/36/sheet.4bpp.lz"
Childre36_Pal: .incbin "sprites/object/childre/36/sheet.gbapal"

ChildreEarShot_Tiles: .incbin "sprites/object/childre/ear_shot/sheet.4bpp.lz"
ChildreEarShot_Pal: .incbin "sprites/object/childre/ear_shot/sheet.gbapal"

Childre38_Tiles: .incbin "sprites/object/childre/38/sheet.4bpp.lz"
Childre38_Pal: .incbin "sprites/object/childre/38/sheet.gbapal"

EnemyPantheonAqua_Tiles: .incbin "sprites/object/enemy/pantheon_aqua/sheet.4bpp"
EnemyPantheonAqua_Pal: .incbin "sprites/object/enemy/pantheon_aqua/sheet.gbapal"

EnemySnakecord_Tiles: .incbin "sprites/object/enemy/snakecord/sheet.4bpp"
EnemySnakecord_Pal: .incbin "sprites/object/enemy/snakecord/sheet.gbapal"

Hammer_Tiles: .incbin "sprites/object/hammer/sheet.4bpp"
Hammer_Pal: .incbin "sprites/object/hammer/sheet.gbapal"

EnemyPurpleNerple_Tiles: .incbin "sprites/object/enemy/purple_nerple/sheet.4bpp"
EnemyPurpleNerple_Pal: .incbin "sprites/object/enemy/purple_nerple/sheet.gbapal"

WormerBody_Tiles: .incbin "sprites/object/wormer/body/sheet.4bpp.lz"
WormerBody_Pal: .incbin "sprites/object/wormer/body/body.gbapal"

WormerRockDrone_Tiles: .incbin "sprites/object/wormer/rock_drone/sheet.4bpp.lz"
WormerRockDrone_Pal: .incbin "sprites/object/wormer/rock_drone/rock_drone.gbapal"

MinigamePhantomMine_Tiles: .incbin "sprites/object/minigame/phantom/mine/sheet.4bpp"
MinigamePhantomMine_Pal: .incbin "sprites/object/minigame/phantom/mine/sheet.gbapal"

EnemyVolcaire_Tiles: .incbin "sprites/object/enemy/volcaire/sheet.4bpp"
EnemyVolcaire_Pal: .incbin "sprites/object/enemy/volcaire/sheet.gbapal"

EnemyTileCannon_Tiles: .incbin "sprites/object/enemy/tile_cannon/sheet.4bpp"
EnemyTileCannon_Pal: .incbin "sprites/object/enemy/tile_cannon/sheet.gbapal"

BabyElf48_Tiles: .incbin "sprites/object/baby_elf/48/sheet.4bpp.lz"
BabyElf48_Pal: .incbin "sprites/object/baby_elf/48/sheet.gbapal"

BabyElf49_Tiles: .incbin "sprites/object/baby_elf/49/sheet.4bpp.lz"
BabyElf49_Pal: .incbin "sprites/object/baby_elf/49/sheet.gbapal"

BabyElf50_Tiles: .incbin "sprites/object/baby_elf/50/sheet.4bpp.lz"
BabyElf50_Pal: .incbin "sprites/object/baby_elf/50/50.gbapal"

BabyElf51_Tiles: .incbin "sprites/object/baby_elf/51/sheet.4bpp.lz"
BabyElf51_Pal: .incbin "sprites/object/baby_elf/51/sheet.gbapal"

BabyElf52_Tiles: .incbin "sprites/object/baby_elf/52/sheet.4bpp.lz"
BabyElf52_Pal: .incbin "sprites/object/baby_elf/52/sheet.gbapal"

EnemyShelluno_Tiles: .incbin "sprites/object/enemy/shelluno/sheet.4bpp"
EnemyShelluno_Pal: .incbin "sprites/object/enemy/shelluno/shelluno.gbapal"

DeathtanzRock_Tiles: .incbin "sprites/object/deathtanz/rock/sheet.4bpp.lz"
DeathtanzRock_Pal: .incbin "sprites/object/deathtanz/rock/sheet.gbapal"

DeathtanzProjectile_Tiles: .incbin "sprites/object/deathtanz/projectile/sheet.4bpp.lz"
DeathtanzProjectile_Pal: .incbin "sprites/object/deathtanz/projectile/projectile.gbapal"

EnemyHeavyCannon_Tiles: .incbin "sprites/object/enemy/heavy_cannon/sheet.4bpp"
EnemyHeavyCannon_Pal: .incbin "sprites/object/enemy/heavy_cannon/sheet.gbapal"

VolcanoGeyser_Tiles: .incbin "sprites/object/volcano/geyser/sheet.4bpp"
VolcanoGeyser_Pal: .incbin "sprites/object/volcano/geyser/sheet.gbapal"

VolcanoGeyserPlatform_Tiles: .incbin "sprites/object/volcano/geyser_platform/sheet.4bpp"
VolcanoGeyserPlatform_Pal: .incbin "sprites/object/volcano/geyser_platform/sheet.gbapal"

VolcanoLavaRiverPlatform_Tiles: .incbin "sprites/object/volcano/lava_river_platform/sheet.4bpp"
VolcanoLavaRiverPlatform_Pal: .incbin "sprites/object/volcano/lava_river_platform/sheet.gbapal"

ExlifeIndicator_Tiles: .incbin "sprites/object/exlife_indicator/sheet.4bpp.lz"
ExlifeIndicator_Pal:

Object61_Tiles: .incbin "sprites/object/61/sheet.4bpp"
Object61_Pal:

EnemyBeetank_Tiles: .incbin "sprites/object/enemy/beetank/sheet.4bpp"
EnemyBeetank_Pal: .incbin "sprites/object/enemy/beetank/sheet.gbapal"

EnemySwordy_Tiles: .incbin "sprites/object/enemy/swordy/sheet.4bpp"
EnemySwordy_Pal: .incbin "sprites/object/enemy/swordy/sheet.gbapal"

Iceball_Tiles: .incbin "sprites/object/iceball/sheet.4bpp.lz"
Iceball_Pal: .incbin "sprites/object/iceball/sheet.gbapal"

EnemyPuffyBody_Tiles: .incbin "sprites/object/enemy/puffy/body/sheet.4bpp"
EnemyPuffyBody_Pal: .incbin "sprites/object/enemy/puffy/body/sheet.gbapal"

EnemyPuffyBubble_Tiles: .incbin "sprites/object/enemy/puffy/bubble/sheet.4bpp"
EnemyPuffyBubble_Pal: .incbin "sprites/object/enemy/puffy/bubble/sheet.gbapal"

EnemyCrossbyne_Tiles: .incbin "sprites/object/enemy/crossbyne/sheet.4bpp"
EnemyCrossbyne_Pal: .incbin "sprites/object/enemy/crossbyne/sheet.gbapal"

OldResidentialFallRock_Tiles: .incbin "sprites/object/old_residential/fall_rock/sheet.4bpp"
OldResidentialFallRock_Pal: .incbin "sprites/object/old_residential/fall_rock/sheet.gbapal"

ExSkillIcon_Tiles: .incbin "sprites/object/menu/exskill_icon/sheet.4bpp"
ExSkillIcon_Pal: .incbin "sprites/object/menu/exskill_icon/exskill_icon.gbapal"

BeeServer_Tiles: .incbin "sprites/object/bee_server/sheet.4bpp.lz"
BeeServer_Pal: .incbin "sprites/object/bee_server/sheet.gbapal"

EnemyMellnet_Tiles: .incbin "sprites/object/enemy/mellnet/sheet.4bpp"
EnemyMellnet_Pal: .incbin "sprites/object/enemy/mellnet/mellnet.gbapal"

Object72_Tiles: .incbin "sprites/object/72/sheet.4bpp"
Object72_Pal: .incbin "sprites/object/72/sheet.gbapal"

AnubisRod_Tiles: .incbin "sprites/object/anubis/rod/sheet.4bpp.lz"
AnubisRod_Pal: .incbin "sprites/object/anubis/rod/sheet.gbapal"

AnubisSand_Tiles: .incbin "sprites/object/anubis/sand/sheet.4bpp.lz"
AnubisSand_Pal: .incbin "sprites/object/anubis/sand/sheet.gbapal"

AnubisCoffin_Tiles: .incbin "sprites/object/anubis/coffin/sheet.4bpp"
AnubisCoffin_Pal: .incbin "sprites/object/anubis/coffin/sheet.gbapal"

EnemyPantheonZombie_Tiles: .incbin "sprites/object/enemy/pantheon_zombie/sheet.4bpp"
EnemyPantheonZombie_Pal: .incbin "sprites/object/enemy/pantheon_zombie/sheet.gbapal"

PantheonAquaModBody_Tiles: .incbin "sprites/object/pantheon_aqua_mod/body/sheet.4bpp.lz"
PantheonAquaModBody_Pal: .incbin "sprites/object/pantheon_aqua_mod/body/sheet.gbapal"

PantheonAquaModProjectile_Tiles: .incbin "sprites/object/pantheon_aqua_mod/projectile/sheet.4bpp.lz"
PantheonAquaModProjectile_Pal: .incbin "sprites/object/pantheon_aqua_mod/projectile/sheet.gbapal"

PantheonAquaModRock_Tiles: .incbin "sprites/object/pantheon_aqua_mod/rock/sheet.4bpp.lz"
PantheonAquaModRock_Pal: .incbin "sprites/object/pantheon_aqua_mod/rock/sheet.gbapal"

Object80_Tiles: .incbin "sprites/object/80/sheet.4bpp.lz"
Object80_Pal: .incbin "sprites/object/80/sheet.gbapal"

MotherElf81_Tiles: .incbin "sprites/object/mother_elf/81/sheet.4bpp"
MotherElf81_Pal: .incbin "sprites/object/mother_elf/81/81.gbapal"

MenuElfMenu_Tiles: .incbin "sprites/object/menu/elf_menu/sheet.4bpp.lz"
MenuElfMenu_Pal: .incbin "sprites/object/menu/elf_menu/elf_menu.gbapal"

MenuElfMenuIcon_Tiles: .incbin "sprites/object/menu/elf_menu_icon/sheet.4bpp.lz"
MenuElfMenuIcon_Pal: .incbin "sprites/object/menu/elf_menu_icon/sheet.gbapal"

LocomoIfBody_Tiles: .incbin "sprites/object/locomo_if/body/sheet.4bpp.lz"
LocomoIfBody_Pal: .incbin "sprites/object/locomo_if/body/sheet.gbapal"

LocomoIfPlatform_Tiles: .incbin "sprites/object/locomo_if/platform/sheet.4bpp.lz"
LocomoIfPlatform_Pal: .incbin "sprites/object/locomo_if/platform/sheet.gbapal"

LocomoIfFlame_Tiles: .incbin "sprites/object/locomo_if/flame/sheet.4bpp.lz"
LocomoIfFlame_Pal: .incbin "sprites/object/locomo_if/flame/sheet.gbapal"

LocomoIfChill_Tiles: .incbin "sprites/object/locomo_if/chill/sheet.4bpp.lz"
LocomoIfChill_Pal: .incbin "sprites/object/locomo_if/chill/sheet.gbapal"

LocomoIfIce_Tiles: .incbin "sprites/object/locomo_if/ice/sheet.4bpp"
LocomoIfIce_Pal: .incbin "sprites/object/locomo_if/ice/sheet.gbapal"

GlacierleHand_Tiles: .incbin "sprites/object/glacierle/hand/sheet.4bpp.lz"
GlacierleHand_Pal: .incbin "sprites/object/glacierle/hand/sheet.gbapal"

GlacierleIcicle_Tiles: .incbin "sprites/object/glacierle/icicle/sheet.4bpp"
GlacierleIcicle_Pal: .incbin "sprites/object/glacierle/icicle/sheet.gbapal"

CopyXFireShot_Tiles: .incbin "sprites/object/copy_x/fire_shot/sheet.4bpp.lz"
CopyXFireShot_Pal: .incbin "sprites/object/copy_x/fire_shot/sheet.gbapal"

CopyXElecShot_Tiles: .incbin "sprites/object/copy_x/elec_shot/sheet.4bpp.lz"
CopyXElecShot_Pal: .incbin "sprites/object/copy_x/elec_shot/sheet.gbapal"

CopyXNormalShot_Tiles: .incbin "sprites/object/copy_x/normal_shot/sheet.4bpp.lz"
CopyXNormalShot_Pal: .incbin "sprites/object/copy_x/normal_shot/sheet.gbapal"

CopyXSlidingSpark_Tiles: .incbin "sprites/object/copy_x/sliding_spark/sheet.4bpp.lz"
CopyXSlidingSpark_Pal: .incbin "sprites/object/copy_x/sliding_spark/sheet.gbapal"

CopyXChargeEffect_Tiles: .incbin "sprites/object/copy_x/charge_effect/sheet.4bpp.lz"
CopyXChargeEffect_Pal: .incbin "sprites/object/copy_x/charge_effect/sheet.gbapal"

CopyXReflectLaser_Tiles: .incbin "sprites/object/copy_x/reflect_laser/sheet.4bpp.lz"
CopyXReflectLaser_Pal: .incbin "sprites/object/copy_x/reflect_laser/sheet.gbapal"

CopyX97_Tiles: .incbin "sprites/object/copy_x/97/sheet.4bpp.lz"
CopyX97_Pal: .incbin "sprites/object/copy_x/97/sheet.gbapal"

BlizzackIce_Tiles: .incbin "sprites/object/blizzack/ice/sheet.4bpp.lz"
BlizzackIce_Pal: .incbin "sprites/object/blizzack/ice/sheet.gbapal"

BlizzackChill_Tiles: .incbin "sprites/object/blizzack/chill/sheet.4bpp.lz"
BlizzackChill_Pal: .incbin "sprites/object/blizzack/chill/sheet.gbapal"

BlizzackShoulder_Tiles: .incbin "sprites/object/blizzack/shoulder/sheet.4bpp.lz"
BlizzackShoulder_Pal: .incbin "sprites/object/blizzack/shoulder/sheet.gbapal"

Omega1wSword_Tiles: .incbin "sprites/object/omega_white/sword/sheet.4bpp.lz"
Omega1wSword_Pal: .incbin "sprites/object/omega_white/sword/sheet.gbapal"

EnemyEyeCannon_Tiles: .incbin "sprites/object/enemy/eye_cannon/sheet.4bpp"
EnemyEyeCannon_Pal: .incbin "sprites/object/enemy/eye_cannon/sheet.gbapal"

EnemyGallisni_Tiles: .incbin "sprites/object/enemy/gallisni/sheet.4bpp"
EnemyGallisni_Pal: .incbin "sprites/object/enemy/gallisni/sheet.gbapal"

EnemyCapsuleCannon_Tiles: .incbin "sprites/object/enemy/capsule_cannon/sheet.4bpp"
EnemyCapsuleCannon_Pal: .incbin "sprites/object/enemy/capsule_cannon/capsule_cannon.gbapal"

EnemyPantheonBomber_Tiles: .incbin "sprites/object/enemy/pantheon_bomber/sheet.4bpp"
EnemyPantheonBomber_Pal: .incbin "sprites/object/enemy/pantheon_bomber/sheet.gbapal"

HanumachineObj_Tiles: .incbin "sprites/object/hanumachine_obj/sheet.4bpp.lz"
HanumachineObj_Pal: .incbin "sprites/object/hanumachine_obj/sheet.gbapal"

EnemyMothjiro_Tiles: .incbin "sprites/object/enemy/mothjiro/sheet.4bpp"
EnemyMothjiro_Pal: .incbin "sprites/object/enemy/mothjiro/sheet.gbapal"

SubArcadiaPlatform_Tiles: .incbin "sprites/object/sub_arcadia_platform/sheet.4bpp"
SubArcadiaPlatform_Pal: .incbin "sprites/object/sub_arcadia_platform/sheet.gbapal"

EnemyPantheonBase_Tiles: .incbin "sprites/object/enemy/pantheon_base/sheet.4bpp"
EnemyPantheonBase_Pal: .incbin "sprites/object/enemy/pantheon_base/sheet.gbapal"

EnemyCarrybeeG_Tiles: .incbin "sprites/object/enemy/carrybee_g/sheet.4bpp"
EnemyCarrybeeG_Pal: .incbin "sprites/object/enemy/carrybee_g/sheet.gbapal"

Rocket_Tiles: .incbin "sprites/object/rocket/sheet.4bpp"
Rocket_Pal: .incbin "sprites/object/rocket/sheet.gbapal"

AnatreCube_Tiles: .incbin "sprites/object/anatre_cube/sheet.4bpp"
AnatreCube_Pal: .incbin "sprites/object/anatre_cube/sheet.gbapal"

EnemyGeneratorCannon_Tiles: .incbin "sprites/object/enemy/generator_cannon/sheet.4bpp"
EnemyGeneratorCannon_Pal: .incbin "sprites/object/enemy/generator_cannon/sheet.gbapal"

EnemyKeaton_Tiles: .incbin "sprites/object/enemy/keaton/sheet.4bpp"
EnemyKeaton_Pal: .incbin "sprites/object/enemy/keaton/sheet.gbapal"

ResistanceBaseElevatorDefault_Tiles: .incbin "sprites/object/resistance_base/elevator/default/sheet.4bpp"
ResistanceBaseElevatorDefault_Pal: .incbin "sprites/object/resistance_base/elevator/default/sheet.gbapal"

Deathlock_Tiles: .incbin "sprites/object/enemy/deathlock/sheet.4bpp"
Deathlock_Pal: .incbin "sprites/object/enemy/deathlock/sheet.gbapal"

EnemyClaveker_Tiles: .incbin "sprites/object/enemy/claveker/sheet.4bpp"
EnemyClaveker_Pal: .incbin "sprites/object/enemy/claveker/sheet.gbapal"

LeverSwitchRed_Tiles: .incbin "sprites/object/lever_switch/red/sheet.4bpp"
LeverSwitchRed_Pal: .incbin "sprites/object/lever_switch/red/sheet.gbapal"

EnemySeimeran_Tiles: .incbin "sprites/object/enemy/seimeran/sheet.4bpp"
EnemySeimeran_Pal: .incbin "sprites/object/enemy/seimeran/sheet.gbapal"

Door2dGrayHorizontal_Tiles: .incbin "sprites/object/door_2d/gray/horizontal/sheet.4bpp"
Door2dGrayHorizontal_Pal: .incbin "sprites/object/door_2d/gray/horizontal/sheet.gbapal"

EnemyTurtloidS_Tiles: .incbin "sprites/object/enemy/turtloid_s/sheet.4bpp"
EnemyTurtloidS_Pal: .incbin "sprites/object/enemy/turtloid_s/sheet.gbapal"

Door2dGrayVertical_Tiles: .incbin "sprites/object/door_2d/gray/vertical/sheet.4bpp"
Door2dGrayVertical_Pal: .incbin "sprites/object/door_2d/gray/vertical/sheet.gbapal"

Teleportal_Tiles: .incbin "sprites/object/teleportal/sheet.4bpp"
Teleportal_Pal: .incbin "sprites/object/teleportal/sheet.gbapal"

AreaX2Platform_Tiles: .incbin "sprites/object/area_x2_platform/sheet.4bpp"
AreaX2Platform_Pal: .incbin "sprites/object/area_x2_platform/sheet.gbapal"

WeilLaboPlatform_Tiles: .incbin "sprites/object/weil_labo_platform/sheet.4bpp"
WeilLaboPlatform_Pal: .incbin "sprites/object/weil_labo_platform/weil_labo_platform.gbapal"

EnemyPetatria_Tiles: .incbin "sprites/object/enemy/petatria/sheet.4bpp"
EnemyPetatria_Pal: .incbin "sprites/object/enemy/petatria/sheet.gbapal"

DisabledDisk_Tiles: .incbin "sprites/object/disabled_disk/sheet.4bpp.lz"
DisabledDisk_Pal: .incbin "sprites/object/disabled_disk/sheet.gbapal"

Object128_Tiles: .incbin "sprites/object/128/sheet.4bpp.lz"
Object128_Pal: .incbin "sprites/object/128/sheet.gbapal"

Subtank2_Tiles: .incbin "sprites/object/subtank2/sheet.4bpp.lz"
Subtank2_Pal: .incbin "sprites/object/subtank2/sheet.gbapal"

PrologueMob_Tiles: .incbin "sprites/object/prologue/mob/sheet.4bpp.lz"
PrologueMob_Pal: .incbin "sprites/object/prologue/mob/sheet.gbapal"

PrologueCutsceneMob_Tiles: .incbin "sprites/object/prologue/cutscene_mob/sheet.4bpp.lz"
PrologueCutsceneMob_Pal: .incbin "sprites/object/prologue/cutscene_mob/sheet.gbapal"

PrologueCutsceneZero_Tiles: .incbin "sprites/object/prologue/cutscene_zero/sheet.4bpp.lz"
PrologueCutsceneZero_Pal: .incbin "sprites/object/prologue/cutscene_zero/sheet.gbapal"

PrologueCutsceneCiel_Tiles: .incbin "sprites/object/prologue/cutscene_ciel/sheet.4bpp.lz"
PrologueCutsceneCiel_Pal: .incbin "sprites/object/prologue/cutscene_ciel/sheet.gbapal"

PhantomNinjaStar_Tiles: .incbin "sprites/object/phantom/ninja_star/sheet.4bpp.lz"
PhantomNinjaStar_Pal: .incbin "sprites/object/phantom/ninja_star/sheet.gbapal"

Phantom135_Tiles: .incbin "sprites/object/phantom/135/sheet.4bpp.lz"
Phantom135_Pal: .incbin "sprites/object/phantom/135/sheet.gbapal"

PhantomMakibishi_Tiles: .incbin "sprites/object/phantom/makibishi/sheet.4bpp.lz"
PhantomMakibishi_Pal: .incbin "sprites/object/phantom/makibishi/sheet.gbapal"

ResistanceBaseElevatorWood_Tiles: .incbin "sprites/object/resistance_base/elevator/wood/sheet.4bpp"
ResistanceBaseElevatorWood_Pal: .incbin "sprites/object/resistance_base/elevator/wood/sheet.gbapal"

ResistanceBaseElevatorMmx_Tiles: .incbin "sprites/object/resistance_base/elevator/mmx/sheet.4bpp"
ResistanceBaseElevatorMmx_Pal: .incbin "sprites/object/resistance_base/elevator/mmx/sheet.gbapal"

EnergyFacilityBtn_Tiles: .incbin "sprites/object/energy_facility_btn/sheet.4bpp.lz"
EnergyFacilityBtn_Pal: .incbin "sprites/object/energy_facility_btn/sheet.gbapal"

ResistanceMob_Tiles: .incbin "sprites/object/resistance/mob/sheet.4bpp.lz"
ResistanceMob_Pal: .incbin "sprites/object/resistance/mob/sheet.gbapal"

EnemyShotloid_Tiles: .incbin "sprites/object/enemy/shotloid/sheet.4bpp"
EnemyShotloid_Pal: .incbin "sprites/object/enemy/shotloid/sheet.gbapal"

ResistanceBaseCielComp0_Tiles: .incbin "sprites/object/resistance_base/ciel_comp/0/sheet.4bpp.lz"
ResistanceBaseCielComp0_Pal: .incbin "sprites/object/resistance_base/ciel_comp/0/sheet.gbapal"

ResistanceBaseCielComp1_Tiles: .incbin "sprites/object/resistance_base/ciel_comp/1/sheet.4bpp.lz"
ResistanceBaseCielComp1_Pal: .incbin "sprites/object/resistance_base/ciel_comp/1/sheet.gbapal"

ResistanceBaseCielComp2_Tiles: .incbin "sprites/object/resistance_base/ciel_comp/2/sheet.4bpp.lz"
ResistanceBaseCielComp2_Pal: .incbin "sprites/object/resistance_base/ciel_comp/2/sheet.gbapal"

ResistanceBaseCielComp3_Tiles: .incbin "sprites/object/resistance_base/ciel_comp/3/sheet.4bpp.lz"
ResistanceBaseCielComp3_Pal: .incbin "sprites/object/resistance_base/ciel_comp/3/sheet.gbapal"

ResistanceBaseCielComp4_Tiles: .incbin "sprites/object/resistance_base/ciel_comp/4/sheet.4bpp.lz"
ResistanceBaseCielComp4_Pal: .incbin "sprites/object/resistance_base/ciel_comp/4/sheet.gbapal"

LogoMegaman_Tiles: .incbin "sprites/object/logo/megaman/sheet.4bpp.lz"
LogoMegaman_Pal: .incbin "sprites/object/logo/megaman/sheet.gbapal"

LogoZ_Tiles: .incbin "sprites/object/logo/z/sheet.4bpp.lz"
LogoZ_Pal: .incbin "sprites/object/logo/z/sheet.gbapal"

MissilePlatform_Tiles: .incbin "sprites/object/missile_platform/sheet.4bpp"
MissilePlatform_Pal: .incbin "sprites/object/missile_platform/sheet.gbapal"

MotherElf152_Tiles: .incbin "sprites/object/mother_elf/152/sheet.4bpp"
MotherElf152_Pal: .incbin "sprites/object/mother_elf/152/152.gbapal"

VolcanoCoffin_Tiles: .incbin "sprites/object/volcano/coffin/sheet.4bpp"
VolcanoCoffin_Pal: .incbin "sprites/object/volcano/coffin/sheet.gbapal"

GiantElevatorPier_Tiles: .incbin "sprites/object/giant_elevator_pier/sheet.4bpp"
GiantElevatorPier_Pal: .incbin "sprites/object/giant_elevator_pier/sheet.gbapal"

GiantElevatorPlatform_Tiles: .incbin "sprites/object/giant_elevator_platform/sheet.4bpp"
GiantElevatorPlatform_Pal: .incbin "sprites/object/giant_elevator_platform/sheet.gbapal"

Object156_Tiles: .incbin "sprites/object/156/sheet.4bpp"
Object156_Pal: .incbin "sprites/object/156/sheet.gbapal"

Smoke157_Tiles: .incbin "sprites/object/smoke_157/sheet.4bpp"
Smoke157_Pal: .incbin "sprites/object/smoke_157/sheet.gbapal"

MinigameZero_Tiles: .incbin "sprites/object/minigame/zero/sheet.4bpp.lz"
MinigameZero_Pal: .incbin "sprites/object/minigame/zero/sheet.gbapal"

MinigameCopyX_Tiles: .incbin "sprites/object/minigame/copy_x/sheet.4bpp.lz"
MinigameCopyX_Pal: .incbin "sprites/object/minigame/copy_x/sheet.gbapal"

MinigamePhantomIcon_Tiles: .incbin "sprites/object/minigame/phantom/icon/sheet.4bpp.lz"
MinigamePhantomIcon_Pal: .incbin "sprites/object/minigame/phantom/icon/sheet.gbapal"

MinigameHarpuia_Tiles: .incbin "sprites/object/minigame/harpuia/sheet.4bpp.lz"
MinigameHarpuia_Pal: .incbin "sprites/object/minigame/harpuia/sheet.gbapal"

ResistanceBasePaintingMmbn_Tiles: .incbin "sprites/object/resistance_base/painting/mmbn/sheet.4bpp"
ResistanceBasePaintingMmbn_Pal: .incbin "sprites/object/resistance_base/painting/mmbn/sheet.gbapal"

ResistanceBaseGraffitiZero1_Tiles: .incbin "sprites/object/resistance_base/graffiti/zero1/sheet.4bpp"
ResistanceBaseGraffitiZero1_Pal: .incbin "sprites/object/resistance_base/graffiti/zero1/sheet.gbapal"

ResistanceBaseGraffitiCiel_Tiles: .incbin "sprites/object/resistance_base/graffiti/ciel/sheet.4bpp"
ResistanceBaseGraffitiCiel_Pal: .incbin "sprites/object/resistance_base/graffiti/ciel/sheet.gbapal"

ResistanceBaseGraffitiZero2_Tiles: .incbin "sprites/object/resistance_base/graffiti/zero2/sheet.4bpp"
ResistanceBaseGraffitiZero2_Pal: .incbin "sprites/object/resistance_base/graffiti/zero2/sheet.gbapal"

ResistanceBasePaintingCiel_Tiles: .incbin "sprites/object/resistance_base/painting/ciel/sheet.4bpp"
ResistanceBasePaintingCiel_Pal: .incbin "sprites/object/resistance_base/painting/ciel/sheet.gbapal"

LifeEnergyDefault_Tiles: .incbin "sprites/object/life_energy/default/sheet.4bpp.lz"
LifeEnergyDefault_Pal: .incbin "sprites/object/life_energy/default/sheet.gbapal"

LifeEnergyX_Tiles: .incbin "sprites/object/life_energy/x/sheet.4bpp.lz"
LifeEnergyX_Pal: .incbin "sprites/object/life_energy/x/sheet.gbapal"

LifeEnergyTank_Tiles: .incbin "sprites/object/life_energy/tank/sheet.4bpp.lz"
LifeEnergyTank_Pal: .incbin "sprites/object/life_energy/tank/sheet.gbapal"

EcrystalDefault_Tiles: .incbin "sprites/object/ecrystal/default/sheet.4bpp.lz"
EcrystalDefault_Pal: .incbin "sprites/object/ecrystal/default/sheet.gbapal"

EcrystalBall_Tiles: .incbin "sprites/object/ecrystal/ball/sheet.4bpp.lz"
EcrystalBall_Pal: .incbin "sprites/object/ecrystal/ball/sheet.gbapal"

EcrystalGreen_Tiles: .incbin "sprites/object/ecrystal/green/sheet.4bpp.lz"
EcrystalGreen_Pal: .incbin "sprites/object/ecrystal/green/sheet.gbapal"

ExlifeDefault_Tiles: .incbin "sprites/object/exlife/default/sheet.4bpp.lz"
ExlifeDefault_Pal: .incbin "sprites/object/exlife/default/sheet.gbapal"

ExlifeBlue_Tiles: .incbin "sprites/object/exlife/blue/sheet.4bpp.lz"
ExlifeBlue_Pal: .incbin "sprites/object/exlife/blue/sheet.gbapal"

ExlifeGreen_Tiles: .incbin "sprites/object/exlife/green/sheet.4bpp.lz"
ExlifeGreen_Pal: .incbin "sprites/object/exlife/green/sheet.gbapal"

ResultDiskDefault_Tiles: .incbin "sprites/object/result_disk/default/sheet.4bpp.lz"
ResultDiskDefault_Pal: .incbin "sprites/object/result_disk/default/sheet.gbapal"

ResultDiskBlue_Tiles: .incbin "sprites/object/result_disk/blue/sheet.4bpp.lz"
ResultDiskBlue_Pal: .incbin "sprites/object/result_disk/blue/sheet.gbapal"

ResultDiskRed_Tiles: .incbin "sprites/object/result_disk/red/sheet.4bpp.lz"
ResultDiskRed_Pal: .incbin "sprites/object/result_disk/red/sheet.gbapal"

Object179_Tiles: .incbin "sprites/object/179/sheet.4bpp.lz"
Object179_Pal:

OceanChildreShip_Tiles: .incbin "sprites/object/ocean/childre_ship/sheet.4bpp"
OceanChildreShip_Pal: .incbin "sprites/object/ocean/childre_ship/sheet.gbapal"

OceanSeaLevelButton_Tiles: .incbin "sprites/object/ocean/sea_level_button/sheet.4bpp"
OceanSeaLevelButton_Pal: .incbin "sprites/object/ocean/sea_level_button/sheet.gbapal"

Ocean182_Tiles: .incbin "sprites/object/ocean/182/sheet.4bpp"
Ocean182_Pal: .incbin "sprites/object/ocean/182/sheet.gbapal"

OceanChildreShipSonicWave_Tiles: .incbin "sprites/object/ocean/childre_ship_sonic_wave/sheet.4bpp"
OceanChildreShipSonicWave_Pal:

X_Tiles: .incbin "sprites/object/x/sheet.4bpp"
X_Pal: .incbin "sprites/object/x/sheet.gbapal"

OmegaZxFloatingRock_Tiles: .incbin "sprites/object/omega_zx_floating_rock/sheet.4bpp.lz"
OmegaZxFloatingRock_Pal: .incbin "sprites/object/omega_zx_floating_rock/sheet.gbapal"

Object186_Tiles: .incbin "sprites/object/186/sheet.4bpp.lz"
Object186_Pal: .incbin "sprites/object/186/sheet.gbapal"

ResistanceAlouette_Tiles: .incbin "sprites/object/resistance/alouette/sheet.4bpp"
ResistanceAlouette_Pal: .incbin "sprites/object/resistance/alouette/alouette.gbapal"

ResistanceKiss_Tiles: .incbin "sprites/object/resistance/kiss/sheet.4bpp.lz"
ResistanceKiss_Pal: .incbin "sprites/object/resistance/kiss/sheet.gbapal"

ResistanceFaucon_Tiles: .incbin "sprites/object/resistance/faucon/sheet.4bpp.lz"
ResistanceFaucon_Pal: .incbin "sprites/object/resistance/faucon/sheet.gbapal"

ResistanceHirondelle_Tiles: .incbin "sprites/object/resistance/hirondelle/sheet.4bpp.lz"
ResistanceHirondelle_Pal: .incbin "sprites/object/resistance/hirondelle/sheet.gbapal"

ResistanceAutruche_Tiles: .incbin "sprites/object/resistance/autruche/sheet.4bpp.lz"
ResistanceAutruche_Pal: .incbin "sprites/object/resistance/autruche/sheet.gbapal"

ResistanceRocinolle_Tiles: .incbin "sprites/object/resistance/rocinolle/sheet.4bpp.lz"
ResistanceRocinolle_Pal: .incbin "sprites/object/resistance/rocinolle/sheet.gbapal"

ResistanceDoigt_Tiles: .incbin "sprites/object/resistance/doigt/sheet.4bpp.lz"
ResistanceDoigt_Pal: .incbin "sprites/object/resistance/doigt/sheet.gbapal"

ResistanceCerveau_Tiles: .incbin "sprites/object/resistance/cerveau/sheet.4bpp.lz"
ResistanceCerveau_Pal: .incbin "sprites/object/resistance/cerveau/sheet.gbapal"

ResistanceHibou_Tiles: .incbin "sprites/object/resistance/hibou/sheet.4bpp.lz"
ResistanceHibou_Pal: .incbin "sprites/object/resistance/hibou/sheet.gbapal"

ResistanceAndrew_Tiles: .incbin "sprites/object/resistance/andrew/sheet.4bpp.lz"
ResistanceAndrew_Pal: .incbin "sprites/object/resistance/andrew/sheet.gbapal"

ResistanceMenart_Tiles: .incbin "sprites/object/resistance/menart/sheet.4bpp.lz"
ResistanceMenart_Pal: .incbin "sprites/object/resistance/menart/sheet.gbapal"

ResistancePerroquiet_Tiles: .incbin "sprites/object/resistance/perroquiet/sheet.4bpp.lz"
ResistancePerroquiet_Pal: .incbin "sprites/object/resistance/perroquiet/sheet.gbapal"

ResistancePic_Tiles: .incbin "sprites/object/resistance/pic/sheet.4bpp.lz"
ResistancePic_Pal: .incbin "sprites/object/resistance/pic/sheet.gbapal"

Smoke_Tiles: .incbin "sprites/object/smoke/sheet.4bpp"
Smoke_Pal: .incbin "sprites/object/smoke/sheet.gbapal"

ResistanceOperator_Tiles: .incbin "sprites/object/resistance/operator/sheet.4bpp.lz"
ResistanceOperator_Pal: .incbin "sprites/object/resistance/operator/sheet.gbapal"

ResistanceBase202_Tiles: .incbin "sprites/object/resistance_base/202/sheet.4bpp.lz"
ResistanceBase202_Pal: .incbin "sprites/object/resistance_base/202/sheet.gbapal"

Iceblock_Tiles: .incbin "sprites/object/iceblock/sheet.4bpp"
Iceblock_Pal: .incbin "sprites/object/iceblock/sheet.gbapal"

ResistanceBase204_Tiles: .incbin "sprites/object/resistance_base/204/sheet.4bpp.lz"
ResistanceBase204_Pal: .incbin "sprites/object/resistance_base/204/sheet.gbapal"

MissionMugshotFirst4_Tiles: .incbin "sprites/object/mission_mugshot/first4/sheet.4bpp.lz"
MissionMugshotFirst4_Pal: .incbin "sprites/object/mission_mugshot/first4/first4.gbapal"

MissionMugshotMiddle4_Tiles: .incbin "sprites/object/mission_mugshot/middle4/sheet.4bpp.lz"
MissionMugshotMiddle4_Pal: .incbin "sprites/object/mission_mugshot/middle4/middle4.gbapal"

MissionMugshotDone_Tiles: .incbin "sprites/object/mission_mugshot/done/sheet.4bpp.lz"
MissionMugshotDone_Pal: .incbin "sprites/object/mission_mugshot/done/sheet.gbapal"

MissionMugshotLater4_Tiles: .incbin "sprites/object/mission_mugshot/later4/sheet.4bpp.lz"
MissionMugshotLater4_Pal: .incbin "sprites/object/mission_mugshot/later4/later4.gbapal"

Number_Tiles: .incbin "sprites/object/number/sheet.4bpp"
Number_Pal:

LeverSwitchYellow_Tiles: .incbin "sprites/object/lever_switch/yellow/sheet.4bpp"
LeverSwitchYellow_Pal: .incbin "sprites/object/lever_switch/yellow/sheet.gbapal"

MenuBorder_Tiles: .incbin "sprites/object/menu/border/sheet.4bpp"
MenuBorder_Pal: .incbin "sprites/object/menu/border/sheet.gbapal"

EnemyPantheonFist_Tiles: .incbin "sprites/object/enemy/pantheon_fist/sheet.4bpp"
EnemyPantheonFist_Pal: .incbin "sprites/object/enemy/pantheon_fist/sheet.gbapal"

EnemyCattatank_Tiles: .incbin "sprites/object/enemy/cattatank/sheet.4bpp"
EnemyCattatank_Pal: .incbin "sprites/object/enemy/cattatank/sheet.gbapal"

EnemySpearook_Tiles: .incbin "sprites/object/enemy/spearook/sheet.4bpp"
EnemySpearook_Pal: .incbin "sprites/object/enemy/spearook/sheet.gbapal"

Object215_Tiles: .incbin "sprites/object/215/sheet.4bpp"
Object215_Pal: .incbin "sprites/object/215/sheet.gbapal"

ResistanceBaseCat216_Tiles: .incbin "sprites/object/resistance_base/cat/216/sheet.4bpp"
ResistanceBaseCat216_Pal: .incbin "sprites/object/resistance_base/cat/216/216.gbapal"

ResistanceBaseCat217_Tiles: .incbin "sprites/object/resistance_base/cat/217/sheet.4bpp"
ResistanceBaseCat217_Pal: .incbin "sprites/object/resistance_base/cat/217/217.gbapal"

ResistanceBaseSeagull_Tiles: .incbin "sprites/object/resistance_base/seagull/sheet.4bpp"
ResistanceBaseSeagull_Pal: .incbin "sprites/object/resistance_base/seagull/sheet.gbapal"

EnemyShellcrawler_Tiles: .incbin "sprites/object/enemy/shellcrawler/sheet.4bpp"
EnemyShellcrawler_Pal: .incbin "sprites/object/enemy/shellcrawler/sheet.gbapal"

EnemyCannonHopper_Tiles: .incbin "sprites/object/enemy/cannon_hopper/sheet.4bpp"
EnemyCannonHopper_Pal: .incbin "sprites/object/enemy/cannon_hopper/sheet.gbapal"

EnemyMettaur_Tiles: .incbin "sprites/object/enemy/mettaur/sheet.4bpp"
EnemyMettaur_Pal: .incbin "sprites/object/enemy/mettaur/sheet.gbapal"

StructuralSteel_Tiles: .incbin "sprites/object/structural_steel/sheet.4bpp"
StructuralSteel_Pal: .incbin "sprites/object/structural_steel/sheet.gbapal"

LightSwitch_Tiles: .incbin "sprites/object/light_switch/sheet.4bpp"
LightSwitch_Pal: .incbin "sprites/object/light_switch/sheet.gbapal"

Rubble_Tiles: .incbin "sprites/object/rubble/sheet.4bpp"
Rubble_Pal: .incbin "sprites/object/rubble/sheet.gbapal"

OmegaWhiteBody_Tiles: .incbin "sprites/object/omega_white/body/sheet.4bpp.lz"
OmegaWhiteBody_Pal: .incbin "sprites/object/omega_white/body/sheet.gbapal"

ContainerCrashed0_Tiles: .incbin "sprites/object/container/crashed/0.4bpp"
ContainerCrashed0_Pal: .incbin "sprites/object/container/crashed/0.gbapal"

ContainerCrashed1_Tiles: .incbin "sprites/object/container/crashed/1.4bpp"
ContainerCrashed1_Pal: .incbin "sprites/object/container/crashed/1.gbapal"

ContainerCrashed2_Tiles: .incbin "sprites/object/container/crashed/2.4bpp"
ContainerCrashed2_Pal: .incbin "sprites/object/container/crashed/2.gbapal"

Subtank_Tiles: .incbin "sprites/object/subtank/sheet.4bpp"
Subtank_Pal: .incbin "sprites/object/subtank/sheet.gbapal"

ResistanceBaseFlyingFish_Tiles: .incbin "sprites/object/resistance_base/flying_fish/sheet.4bpp"
ResistanceBaseFlyingFish_Pal: .incbin "sprites/object/resistance_base/flying_fish/sheet.gbapal"

ResistanceBasePlant_Tiles: .incbin "sprites/object/resistance_base/plant/sheet.4bpp"
ResistanceBasePlant_Pal: .incbin "sprites/object/resistance_base/plant/sheet.gbapal"

CielMinigame232_Tiles: .incbin "sprites/object/ciel_minigame/232/sheet.4bpp.lz"
CielMinigame232_Pal: .incbin "sprites/object/ciel_minigame/232/sheet.gbapal"

CielMinigame233_Tiles: .incbin "sprites/object/ciel_minigame/233/sheet.4bpp.lz"
CielMinigame233_Pal: .incbin "sprites/object/ciel_minigame/233/233.gbapal"

CielMinigame234_Tiles: .incbin "sprites/object/ciel_minigame/234/sheet.4bpp.lz"
CielMinigame234_Pal: .incbin "sprites/object/ciel_minigame/234/sheet.gbapal"

Object235_Tiles: .incbin "sprites/object/235/sheet.4bpp"
Object235_Pal:

Spark_Tiles: .incbin "sprites/object/spark/sheet.4bpp.lz"
Spark_Pal:

Rock237_Tiles: .incbin "sprites/object/rock_237/sheet.4bpp.lz"
Rock237_Pal: .incbin "sprites/object/rock_237/sheet.gbapal"

Object238_Tiles: .incbin "sprites/object/238/sheet.4bpp"
Object238_Pal: .incbin "sprites/object/238/sheet.gbapal"

FishAngelFish_Tiles: .incbin "sprites/object/fish/angel_fish/sheet.4bpp.lz"
FishAngelFish_Pal: .incbin "sprites/object/fish/angel_fish/sheet.gbapal"

FishSeaBream_Tiles: .incbin "sprites/object/fish/sea_bream/sheet.4bpp.lz"
FishSeaBream_Pal: .incbin "sprites/object/fish/sea_bream/sheet.gbapal"

FishCrab_Tiles: .incbin "sprites/object/fish/crab/sheet.4bpp.lz"
FishCrab_Pal: .incbin "sprites/object/fish/crab/sheet.gbapal"

FishSchool_Tiles: .incbin "sprites/object/fish/school/sheet.4bpp.lz"
FishSchool_Pal: .incbin "sprites/object/fish/school/sheet.gbapal"

Object243_Tiles: .incbin "sprites/object/243/sheet.4bpp.lz"
Object243_Pal: .incbin "sprites/object/243/sheet.gbapal"

CopyXMinigameSlot_Tiles: .incbin "sprites/object/copy_x_minigame_slot/sheet.4bpp.lz"
CopyXMinigameSlot_Pal: .incbin "sprites/object/copy_x_minigame_slot/sheet.gbapal"

BossHumanHellbat_Tiles: .incbin "sprites/object/boss_human/hellbat/sheet.4bpp.lz"
BossHumanHellbat_Pal: .incbin "sprites/object/boss_human/hellbat/sheet.gbapal"

BossHumanChildre_Tiles: .incbin "sprites/object/boss_human/childre/sheet.4bpp.lz"
BossHumanChildre_Pal: .incbin "sprites/object/boss_human/childre/sheet.gbapal"

BossHumanBlazin_Tiles: .incbin "sprites/object/boss_human/blazin/sheet.4bpp.lz"
BossHumanBlazin_Pal: .incbin "sprites/object/boss_human/blazin/sheet.gbapal"

BossHumanDeathtanz_Tiles: .incbin "sprites/object/boss_human/deathtanz/sheet.4bpp.lz"
BossHumanDeathtanz_Pal: .incbin "sprites/object/boss_human/deathtanz/sheet.gbapal"

BossHumanGlacierle_Tiles: .incbin "sprites/object/boss_human/glacierle/sheet.4bpp.lz"
BossHumanGlacierle_Pal: .incbin "sprites/object/boss_human/glacierle/sheet.gbapal"

BossHumanCubit_Tiles: .incbin "sprites/object/boss_human/cubit/sheet.4bpp.lz"
BossHumanCubit_Pal: .incbin "sprites/object/boss_human/cubit/sheet.gbapal"

BossHumanTretista_Tiles: .incbin "sprites/object/boss_human/tretista/sheet.4bpp.lz"
BossHumanTretista_Pal: .incbin "sprites/object/boss_human/tretista/sheet.gbapal"

BossHumanVolteel_Tiles: .incbin "sprites/object/boss_human/volteel/sheet.4bpp.lz"
BossHumanVolteel_Pal: .incbin "sprites/object/boss_human/volteel/sheet.gbapal"

Object253_Tiles: .incbin "sprites/object/253/sheet.4bpp"
Object253_Pal: .incbin "sprites/object/253/sheet.gbapal"
