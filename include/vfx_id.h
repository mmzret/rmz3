#ifndef __INCLUDE_VFX_ID_H__
#define __INCLUDE_VFX_ID_H__

// VFX.id
#define VFX_BATTLE 0  // 敵や物が壊れたり当たったりしたときの汎用のエフェクト (オイル, 爆発, 煙, 火花)
#define VFX_BUBBLE 1
#define VFX_Z_CHARGE 2     // ゼロ, オメガゼロのチャージエフェクト(メイン、サブ両方)
#define VFX_UNUSED_3 3     // 不使用, 実装すらない
#define VFX_TIUN_TIUN 4    // ゼロ死亡時のティウンティウン
#define VFX_PLAYER 5       // プレイヤーの動作と武器に付くエフェクト (ダッシュや壁ずりの土埃, チャージセイバーの石ころ, 弾かれた弾の火花など)
#define VFX_AFTER_IMAGE 6  // ゼロ, オメガゼロ のダッシュの残像
#define VFX_CRESCENT 7     // 三日月の部品を伸び縮みや回転させて光らせる演出, 作る経路が見当たらない
#define VFX_SCALED_DASH_DUST 8
#define VFX_THUNDER_EFFECT 9
#define VFX_FLAME_EFFECT 10
#define VFX_ICE_EFFECT 11
#define VFX_RIPPLE 12
#define VFX_UNUSED_13 13  // 不使用, 実装すらない
#define VFX_TELOP 14      // MISSION START, MISSION FAILED, MISSION COMPLETED, WARNING, GAME OVER のテロップ
#define VFX_EMOTION_BUBBLE 15
#define VFX_BROKEN_PART 16  // 敵や物が壊れたときに部品を 1 つ, BrokenPartDef の飛び方で飛ばす
#define VFX_PGUARDIAN_DEBRIS 17
#define VFX_PHUNTER_DEBRIS 18
#define VFX_MEGAMILPA 19  // メガミルパの穴から飛ぶ砂利と, 倒された体が砕けた破片
#define VFX_SHOTCOUNTER_DEBRIS 20
#define VFX_BATRING_DEBRIS 21
#define VFX_SHARKSEAL_X_DEBRIS 22
#define VFX_DEBRIS 23
#define VFX_SHRIMPORIN 24
#define VFX_OMEGA1W 25
#define VFX_ICEBON_MIST 26  // アイスボンの製氷中のもやと, 氷の塊が消えるときのもや
#define VFX_GYRO_CANNON_DEBRIS 27
#define VFX_LAMPLORT_DEBRIS 28
#define VFX_BURNING_FLAME_FX 29
#define VFX_BLAZIN_SLASHED_HALF 30  // 斬られた BOSS_BLAZIN の片割れ, 作る経路が見当たらない (使われるのは ENEMY_BOSS_SLASHED_HALF)
#define VFX_CHILDRE 31              // BOSS_CHILDRE の水しぶきと氷の破片
#define VFX_P_AQUA 32
#define VFX_SNAKECORD 33
#define VFX_BALLCHAIN 34
#define VFX_ORWORMER_DUST_CLOUD 35  // OrWormer の出す土埃のエフェクト
#define VFX_VOLTEEL 36
#define VFX_BABY_ELF 37
#define VFX_SHELLUNO_DEBRIS 38
#define VFX_CIRCLE_WINDOW 39
#define VFX_DEATHTANZ 40  // BOSS_DEATHTANZ の変身の光と壊れた鎌の破片
#define VFX_HELLBAT 41
#define VFX_EXLIFE_INDICATOR 42
#define VFX_FROZEN_GEYSER_SHARD 43
#define VFX_VIRUS_DELETION 44
#define VFX_ICEBALL_PARTICLE 45
#define VFX_TRETISTA 46
#define VFX_ANUBIS 47
#define VFX_ELF_PARTICLE 48
#define VFX_PAQUA_MOD 49
#define VFX_CUBIT 50
#define VFX_LOCOMO_IF_DEBRIS 51
#define VFX_COPYX_AURA 52
#define VFX_COPYX_ICE_PTCL 53
#define VFX_ICICLE_PARTICLE 54
#define VFX_COPYX_GLOW 55
#define VFX_COPYX_LASER_PTCL 56
#define VFX_BLIZZACK 57
#define VFX_OMEGA1G 58
#define VFX_PBOMBER_DEBRIS 59
#define VFX_CAPSULE_CANNON_DEBRIS 60
#define VFX_MOTHJIRO 61
#define VFX_METTAUR_PROPELLER_DEBRIS 62
#define VFX_CARRYBEE_G_DEBRIS 63
#define VFX_OMEGA_ZERO 64
#define VFX_DEATHLOCK_DEBRIS 65
#define VFX_CLAVEKER_DEBRIS 66
#define VFX_PETATRIA_DEBRIS 67
#define VFX_PHANTOM_BURST 68  // BOSS_PHANTOM の煙と, 偽物の分身が倒されたときに散る爆発
#define VFX_OMEGA_ZX 69
#define VFX_ACTOR 70           // イベントの Actor (solid/actor.c) が出す演出
#define VFX_MISSION_SELECT 71  // ミッション選択のボスの顔アイコンと選択枠, 司令室の世界地図上のミッションの場所の点
#define VFX_SHELLCRAWLER_DEBRIS 72
#define VFX_CANNON_HOPPER_DEBRIS 73
#define VFX_CS_ELF 74  // ゼロがサイバー空間に入った時にゼロの周りを飛ぶエルフ
#define VFX_CATTATANK_DEBRIS 75
#define VFX_BOSS_EXPLOSION 76
#define VFX_MINIGAME 77
#define VFX_CIEL_BONUS 78
#define VFX_CIEL_SCORE 79  // シエルのミニゲーム「じゅえるイロイロ」の右下のスコア
#define VFX_SNOW 80        // レジスタンスベースに降ってくる雪1つ1つ
#define VFX_SMALL_NUMBER 81
#define VFX_MINIGAME_MELLNET_DEBRIS 82
#define VFX_EXCEED_BUSTER_NEO_WINDOW 83  // BOSS_OMEGA_ZX の エクシードバスターネオの GBAウィンドウ
#define VFX_TRIPLE_LASER_WINDOW 84       // BOSS_OMEGA_ZX の トリプルレーザーの GBAウィンドウ
#define VFX_COUNT VFX_TRIPLE_LASER_WINDOW + 1

#endif  // __INCLUDE_VFX_ID_H__
