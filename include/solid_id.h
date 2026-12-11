#ifndef __INCLUDE_SOLID_ID_H__
#define __INCLUDE_SOLID_ID_H__

// Solid.id
#define SOLID_ICEBON 0
#define SOLID_ICEBON_ICE 1
#define SOLID_DOOR_2D_BLUE 2
#define SOLID_BURNING_FLAME 3
#define SOLID_IRON_STAR 4
#define SOLID_HEAVY_CANNON 5  // ヘビーキャノン
#define SOLID_LAVA_GEYSER_PLATFORM 6
#define SOLID_LAVA_GEYSER 7
#define SOLID_LAVA_RIVER_PLATFORM 8
#define SOLID_DOOR_3D 9
#define SOLID_CRUMBLING_ROCK 10
#define SOLID_UNK_011 11
#define SOLID_ANUBIS_COFFIN 12
#define SOLID_UNK_013 13
#define SOLID_LOCOMOIF_PLATFORM 14
#define SOLID_GLACIERLE_ICICLE 15
#define SOLID_BLOCK_BREAKER 16
#define SOLID_PLATFORM_SUBARCADIA 17
#define SOLID_SNOWBOARD 18
#define SOLID_BASE_ELEVATOR 19
#define SOLID_DOOR_2D_GRAY_V 20
#define SOLID_ACTOR 21
#define SOLID_DOOR_2D_GRAY_H 22
#define SOLID_TURTLOID_S 23
#define SOLID_PHANTOM_TELEPORTER 24
#define SOLID_PLATFORM_AREAX2_WEILLABO 25
#define SOLID_ICE_BLOCK 26
#define SOLID_ELECTRIC_FIELD 27
#define SOLID_MG_NINJASTAR 28
#define SOLID_MOB_NPC 29
#define SOLID_MAIN_NPC 30
#define SOLID_CYBERSPACE_DOOR 31
#define SOLID_LIGHT_SWITCH 32  // In energy facility
#define SOLID_PLATFORM_33 33   // Unused?
#define SOLID_TOGGLE_SWITCH_RED 34
#define SOLID_CONTAINER 35
#define SOLID_PLATFORM_MISSILE 36
#define SOLID_FLYING_FISH 37  // トビウオ(改造カードでベースに出現)
#define SOLID_SEAGULLS 38     // カモメ
#define SOLID_CAT 39
#define SOLID_MOD_PLANT 40
#define SOLID_VOLCANO_CONTAINER 41
#define SOLID_AMIDA_BAR 42
#define SOLID_GIANT_ELEVATOR_BREAKABLE_WALL 43
#define SOLID_CRUMBLING_SNOW 44
#define SOLID_GE_PIER 45  // 巨大エレベータのエレベータにのるための桟橋
#define SOLID_GE_PLATFORM 46
#define SOLID_ANATRE_CUBE 47  // アナトレーの森でリコイルロッドで押せるキューブ
#define SOLID_CIEL_COMPUTER 48
#define SOLID_GRAFFITI 49
#define SOLID_STRUCTURAL_STEEL 50
#define SOLID_MOD_ELF 51
#define SOLID_TOGGLE_SWITCH_YELLOW 52
#define SOLID_OCEAN_BREAKABLE_WALL 53
#define SOLID_SEA_LV_BTN 54
#define SOLID_CHILDRE_SHIP 55

#define SOLID_ENTITY_COUNT 56

// --------------------------------------------

// SOLID_ACTOR, Solid.work[0]
#define ACTOR_DUMMY 0
#define ACTOR_ZERO_WALK 1        // プロローグで歩行するゼロ
#define ACTOR_CIEL_WALK 2        // プロローグで歩行するシエル
#define ACTOR_RESISTANCE_WALK 3  // プロローグでゼロ, シエルと一緒に歩くレジスタンス兵
#define ACTOR_CIEL_4 4
#define ACTOR_RESISTANCE_MOB_5 5
#define ACTOR_HARPUIA_6 6
#define ACTOR_PANTHEON_HUNTER_7 7
#define ACTOR_SPACECRAFT_DEBRIS 8            // 宇宙船で揺れながら崩れ落ちる壁の破片, チャンクの中のタイルの位置で形と動きが決まり, 一番上の段だけ攻撃判定を持つ
#define ACTOR_CRASHED_PANTHEON 9             // オメガと四天王の戦闘に巻き込まれて死ぬパンテオン3匹
#define ACTOR_OMEGA_HAND 10                  // 宇宙船で画面の右から突き出てくるオメガの腕 (2 度目は攻撃判定を持って押し出してくる)
#define ACTOR_SPACECRAFT_LEVIATHAN 11        // 宇宙船で右から滑り込んでオメガと戦い, 転送で去るレヴィアタン
#define ACTOR_SPACECRAFT_FEFNIR 12           // 宇宙船で右から滑り込んでオメガと戦い, 転送で去るファーブニル
#define ACTOR_SPACECRAFT_FEFNIR_FIREBALL 13  // ACTOR_SPACECRAFT_FEFNIR が出す大きな火球
#define ACTOR_SAVE_SELECT_CIEL 14            // 続きからでセーブデータを選ぶときのシエル
#define ACTOR_TRANS_SERVER 15                // 司令室の真ん中の転送台に浮かぶトランスサーバー
#define ACTOR_OPERATOR 16                    // オペレータ(work[1]でルージュかジョーヌか)
#define ACTOR_SPARK 17                       // 当たり判定つきの大きな火花 (work[1] の下位 4 ビットが当たり判定, 0x10 ならタイル番号を決め直して音を鳴らす)
#define ACTOR_SPACECRAFT_HARPUIA 18          // 宇宙船で転送で現れてオメガと戦い, 転送で去るハルピュイア
#define ACTOR_SPACECRAFT_WEIL 19             // 宇宙船で上から降りてきて, 転送で去るバイル
#define ACTOR_SPACECRAFT_COPY_X 20           // 宇宙船で転送で現れて去るコピーエックス
#define ACTOR_OMEGA_TELEPORT_OUT 21          // 宇宙船でオメガが転送で去るときの光の柱 (ウィンドウで抜いて背景色の白を見せる)
#define ACTOR_RESISTANCE_LEAVE 22            // ゼロがベースに戻ったとき, 司令室から歩いて出ていくプロローグのレジスタンス兵
#define ACTOR_MISSILE_PLATFORM 23            // ミサイル発射の場面でゼロが乗るミサイルの足場 (当たり判定だけで表示はしない)
#define ACTOR_SEARCH_CURSOR 24               // 水没した図書館で検索した時に部屋のドアを囲むカーソル
#define ACTOR_BOSS_HUMAN 25                  // 倒したボスの人型の姿, 合図で光って白い円の中へ消える (work[1] の下位 4 ビットがどのボスか, 16 以上なら転送で現れる)
#define ACTOR_OCEAN_DARK_ELF 26              // 海で現れて, きらめきを残しながら画面の右へ飛び去るダークエルフ
#define ACTOR_OCEAN_CHILDRE 27               // 海の場面で合図で振り向き, 最後は跳んで下へ去るチルドレ
#define ACTOR_OMEGA_TELEPORT_IN 28           // バイル研究所でオメガが転送で現れるときの光の柱 (ウィンドウで抜いて背景色の白を見せる)
#define ACTOR_COLLAPSING_FLOOR 29            // オメガを倒したあとに揺れと煙を出しながら崩れ落ちる床
#define ACTOR_RISING_FLOOR 30                // オメガを倒したあと, ゼロを乗せたまま傾きながら浮き上がる床の破片
#define ACTOR_OMEGA_DEFEAT_FLASH 31          // 倒したオメガ (第1形態) の位置から広がる白い円
#define ACTOR_OMEGA_ZERO_LIGHT 32            // オメガゼロが姿を現す前に立ち上がって画面を覆う光の柱 (ウィンドウで抜いて背景色の白を見せる)
#define ACTOR_ENDING_ZERO 33                 // エンディングで合図で伏せた姿で現れ, 起き上がって歩くゼロ
#define ACTOR_ENDING_X 34                    // エンディングで現れるエックス (work[1] が 0 以外なら乱数で点滅する)
#define ACTOR_ENDING_CIEL 35                 // エンディングのシエル (最後は LOOK_AT で決めた相手の方を向き続ける)
#define ACTOR_ENDING_CERVEAU 36              // エンディングで倒れたゼロのもとに集まるセルヴォ
#define ACTOR_ENDING_RESISTANCE 37           // エンディングで合図で振り向いて左へ走り去るレジスタンス兵 (work[1] で見た目が変わる)
#define ACTOR_ENDING_DARK_ELF 38             // エンディングで漂い, 合図で右上へ飛び去るダークエルフ
#define ACTOR_ZERO_AFTER_OZ 39               // オメガをリンチしてる時のゼロ(プレイヤー)
#define ACTOR_INJURED_OMEGA 40               // 四天王にリンチされるイベントでのオメガ
#define ACTOR_DARKELF_HEAL 41                // オメガをリンチしている場面で現れ, きらめき (ACTOR_VFX_DARK_ELF_HEAL) を落としてオメガを回復させるダークエルフ
#define ACTOR_LAST_HARPUIA 42                // オメガをリンチしてる時のハルピュイア
#define ACTOR_LAST_FEFNIR 43                 // オメガをリンチしてる時のファーブニル
#define ACTOR_LAST_FEFNIR_FIREBALL 44        // オメガをリンチしてる時のファーブニルの火球
#define ACTOR_LAST_LEVIATHAN 45              // オメガをリンチしてる時のレヴィアタン
#define ACTOR_LAST_X 46                      // オメガをリンチしてる時のXのエルフ
#define ACTOR_OLD_RESIDENTIAL_WEIL 47        // 旧住居区のボスを倒したあとに現れ, 転送で去るバイル
#define ACTOR_COPY_X_SEATED 48               // ネオ・アルカディアでハルピュイアと話す, 座ったコピーエックス
#define ACTOR_NEO_ARCADIA_HARPUIA 49         // ネオ・アルカディアで座ったコピーエックスと話すハルピュイア
#define ACTOR_NEO_ARCADIA_WEIL 50            // ネオ・アルカディアでコピーエックスの前に転送で現れるバイル
#define ACTOR_MISSILE_FACTORY_ZERO 51        // ミサイル工場の場面でダッシュしてから転送で去るゼロ
#define ACTOR_MISSILE_FACTORY_OMEGA 52       // ミサイル工場のオメガ (第1形態) の本体, ACTOR_OMEGA_FRONT_HAND と ACTOR_OMEGA_BACK_HAND を出す
#define ACTOR_OMEGA_FRONT_HAND 53            // 親 (owner) のオメガの mode[2] に合わせて構えを変える手前側の腕
#define ACTOR_OMEGA_BACK_HAND 54             // 親 (owner) のオメガの mode[2] に合わせて構えを変える奥側の腕 (OAM の優先度を下げて背景の後ろに置く)
#define ACTOR_MISSILE_FACTORY_DARK_ELF 55    // ミサイル工場で漂い, 合図で右へ流れてから縮んで消えるダークエルフ
#define ACTOR_MISSILE_FACTORY_HARPUIA 56     // ミサイル工場で転送で現れ, 浮いたまま攻撃を受けてから転送で去るハルピュイア
#define ACTOR_AREA_X2_X 57                   // エリアX2で降りてきてホログラムの姿になり, 合図で上へ去るエックス (work[1] が 0 以外なら最初からホログラム)
#define ACTOR_RESISTANCE_MOB_58 58           // 雪原のレジスタンス兵 (合図で振り向いて戻る, 画面から外れたら消える)
#define ACTOR_RESISTANCE_MOB_59 59
#define ACTOR_SUB_ARCADIA_WEIL 60  // サブアルカディアに現れ, 転送で去るバイル
#define ACTOR_HARPUIA_61 61
#define ACTOR_ZERO_62 62
#define ACTOR_CERVEAU_63 63
#define ACTOR_RESISTANCE_MOB_64 64  // 画面の脇から歩いてきて止まるレジスタンス兵 (work[1] の bit0 で来る向き, bit1 で描画の優先度を変える)
#define ACTOR_RESISTANCE_BASE_X 65  // レジスタンスベースで降りてきてホログラムの姿になり, 合図で上へ去るエックス

#define ACTOR_COUNT 66

// --------------------------------------------

// SOLID_MOB_NPC
#define MOB_ANDREW 0
#define MOB_ALOUETTE 1
#define MOB_HIBOU 2
#define MOB_MENART 3
#define MOB_ROCINOLLE 4
#define MOB_HIRONDELLE 5
#define MOB_PIC 6
#define MOB_07 7
#define MOB_08 8
#define MOB_09 9
#define MOB_10 10
#define MOB_11 11
#define MOB_12 12
#define MOB_13 13
#define MOB_14 14
#define MOB_15 15
#define MOB_16 16
#define MOB_17 17
#define MOB_18 18
#define MOB_19 19
#define MOB_20 20
#define MOB_21 21
#define MOB_22 22
#define MOB_23 23
#define MOB_24 24
#define MOB_25 25
#define MOB_26 26

#endif  // __INCLUDE_SOLID_ID_H__
