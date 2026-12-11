#ifndef __INCLUDE_CONSTANTS_MISCS_H__
#define __INCLUDE_CONSTANTS_MISCS_H__

#define FRAME_PER_SECOND 60                        // 1秒のフレーム数
#define SECOND(n) ((int)((n) * FRAME_PER_SECOND))  // 1秒をフレーム数で表す
#define MINUTE(n) SECOND((n) * 60)                 // 1分をフレーム数で表す
#define HOUR(n) MINUTE((n) * 60)                   // 1時間をフレーム数で表す

// ゲームモード
#define GAMEMODE_NORMAL 0
#define GAMEMODE_HARD 1
#define GAMEMODE_ULTIMATE 2

// Element ID
#define ELEMENT_NONE 0
#define ELEMENT_THUNDER 1
#define ELEMENT_FLAME 2
#define ELEMENT_ICE 3

// Entity のルーチン (毎フレーム呼ばれる onUpdate) の番号
// mode[0] に入り, Entity の種類ごとのルーチン表 (XxxRoutine) の添字になる, SET_XXX_ROUTINE で切り替えると mode[1..3] は 0 に戻る
// ENTITY_DIE 以降の Entity は, もういないものとして扱われる (スポーンのカリングや Element_IsEffectDone)
#define ENTITY_INIT 0       // 作られた直後, 初期化して ENTITY_UPDATE に進む
#define ENTITY_UPDATE 1     // ふだんの動き
#define ENTITY_DIE 2        // 倒されたあとの動き (爆発など), 倒されずに消えるときに通ることもある, 終わると ENTITY_DISAPPEAR か ENTITY_EXIT に進む
#define ENTITY_DISAPPEAR 3  // 消す準備, 表示を消して ENTITY_EXIT に進む (DeleteEnemy などの種類ごとの関数), 画面外でカリングされたときもここに来る
#define ENTITY_EXIT 4       // Entity を消してプールに返す (DeleteEntity)

#define DIR_LEFT 0
#define DIR_RIGHT 1

// WeaponIDu8
#define WEAPON_BUSTER 0  // バスター
#define WEAPON_SABER 1   // Zセイバー
#define WEAPON_ROD 2     // リコイルロッド
#define WEAPON_SHIELD 3  // シールドブーメラン
#define WEAPON_KINDS 4
#define WEAPON_NONE 0xFF

#endif  // __INCLUDE_CONSTANTS_MISCS_H__
