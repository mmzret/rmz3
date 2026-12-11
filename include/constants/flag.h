#ifndef __INCLUDE_CONSTANTS_FLAG_H__
#define __INCLUDE_CONSTANTS_FLAG_H__

// gRunProgress.progress.flags
#define FLAG_HARD 0
#define FLAG_ULTIMATE 1
#define FLAG_2 2
#define FLAG_RESUME_SAVED_STAGE 3  // Play_SystemSaveScreen でセーブしたときに立つ, そのデータをロードするとベースではなく stageID のステージから始める
#define IN_CYBERSPACE 4
#define IS_FREERUN 5
#define DEMO_PLAY 6
#define FLAG_SPACECRAFT_DONE 7
#define FLAG_8 8
#define FLAG_GOT_ROD_AND_SHIELD 9  // セルヴォからリコイルロッドとシールドブーメランを受け取った (シミュレーションの結果が出るまでは立っていない)
#define FLAG_10 10
#define FLAG_FIRST4_DONE 11   // Clear first 4 missions (Volcano, Ocean, RepairFactory, OldResidential)
#define FLAG_MISSILE_DONE 12  // Clear Missile Factory
#define FLAG_13 13
#define FLAG_14 14
#define FLAG_MID3_DONE 15    // Clear Medium 3 missions (Twilight Desert, Anatre Forest, Ice Base)
#define FLAG_AREAX2_DONE 16  // Clear Area X2 missions
#define FLAG_17 17
#define FLAG_LATER4_DONE 18  // Clear later 4 missions (Energy Facility, Snowy Plains, Sunken Library, Giant Elevator)
#define FLAG_19 19
#define FLAG_BRAIN_CONTROL 20    // オメガによる洗脳
#define FLAG_SUBARCADIA_DONE 21  // Clear Sub Arcadia missions
#define FLAG_22 22
#define FLAG_PHANTOM_DEFEATED 23  // アンダー・アルカディアのサイバー空間でファントムを倒した
#define FLAG_BOSS_RUSH_0 24
#define FLAG_BOSS_RUSH_1 25
#define FLAG_BOSS_RUSH_2 26
#define FLAG_BOSS_RUSH_3 27
#define FLAG_BOSS_RUSH_4 28
#define FLAG_BOSS_RUSH_5 29
#define FLAG_BOSS_RUSH_6 30
#define FLAG_BOSS_RUSH_7 31
#define PUTITE_ENABLED 32     // 一撃死予防
#define ARMOR_ELF_ENABLED 33  // キーナイト系 (ステージの雑魚敵を消す)
#define GIANT_ELF_ENABLED 34  // ハンマーガ系 (ボスの体力を減らす)
#define TIME_ELF_ENABLED 35   // ストパーラ系 (雑魚敵を停止させる)
#define ELF_B4_ENABLED 36
#define DYLPHINA_ENABLED 37  // デルピーナ(ドロップ率100%)
#define METTAUR_ENABLED 38
#define BYSE_ENABLED 39   // バイッス(ドロップ量2倍)
#define FLAG_RANK_ELF 40  // ランクAにするエルフ (エイーナ系)
#define FLAG_OCEAN_BTN_1 41
#define FLAG_OCEAN_BTN_2 42
#define FLAG_OCEAN_BTN_3 43
#define FLAG_OCEAN_BTN_4 44
#define FLAG_EYE_CANNON_0_DESTROYED 45  // ヘルバットのステージの Eye Cannon (4 体) をそれぞれ壊した, 壊した数だけ Bee Server が出す Mellnet が減る
#define FLAG_EYE_CANNON_1_DESTROYED 46
#define FLAG_EYE_CANNON_2_DESTROYED 47
#define FLAG_EYE_CANNON_3_DESTROYED 48
#define FLAG_GIANT_ELEVATOR_WALL_BROKEN 49  // 巨大エレベーターの壊せる壁を壊した (Progress_Load で下ろす)
#define FLAG_BUSTER_ONLY 50                 // 今のところバスターのみ使用している
#define FLAG_SABER_ONLY 51                  // 今のところセイバーのみ使用している
#define FLAG_52 52
#define FLAG_53 53
#define FLAG_54 54
#define FLAG_55 55
#define FLAG_56 56
#define FLAG_57 57
#define FLAG_58 58
#define FLAG_59 59
#define FLAG_60 60
#define FLAG_61 61
#define FLAG_62 62
#define FLAG_63 63

#endif  // __INCLUDE_CONSTANTS_FLAG_H__
