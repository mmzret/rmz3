#ifndef __INCLUDE_SCRIPT_MACROS_H__
#define __INCLUDE_SCRIPT_MACROS_H__

// src/stage/<stage>/script.c のスクリプト (ScriptCmd の配列) を書くためのマクロ
// 実行するのは src/vm.c (VM_Update) と src/vm_command.c (gVMCommands のハンドラ)

#include "camera.h"
#include "global.h"
#include "vm.h"

#define FRAME 1

// ポインタを ScriptCmd.work に入れる, 型が T でなければコンパイルエラーになる
#define SCRIPT_PTR(T, p) ((u32)(1 ? (p) : (const T*)0))

#define SCRIPT_CMD(op, status, val2, work)          \
  {                                                 \
    .c = {(op), (status), (s16)(val2), (u32)(work)} \
  }

// 0x00
#define GOTO(script) SCRIPT_CMD(0x00, 0, 0, SCRIPT_PTR(ScriptCmd, script))

// 0x01
#define WAIT_AREA_CHANGE() SCRIPT_CMD(0x01, 0, 0, 0)  // ゼロが扉や転送装置でエリアを移り終えるまで待つ
#define WAIT(frames) SCRIPT_CMD(0x01, 1, 0, frames)
#define WAIT_ABS(time) SCRIPT_CMD(0x01, 2, 0, time)  // VM.time が time になるまで待つ

// 0x02
#define SET_TIME(t) SCRIPT_CMD(0x02, 0, 0, t)

// 0x03
#define NOP() SCRIPT_CMD(0x03, 0, 0, 0)

// 0x04
#define RESET_CAMERA(tmpl) SCRIPT_CMD(0x04, 0, 0, SCRIPT_PTR(CameraTemplate, &(tmpl)))

// 0x05
#define ADJUST_CAMERA(sub, val2, work) SCRIPT_CMD(0x05, sub, val2, work)
#define CHANGE_CAMERA_MODE(mode) ADJUST_CAMERA(0, 0, mode)
#define SET_CHASE_MODE(mode) ADJUST_CAMERA(1, 0, mode)
#define SET_CAMERA_FOCUS(slot) ADJUST_CAMERA(2, 0, slot)  // カメラが追う Entity を VM.actors[slot] にする
#define SET_CAMERA_TARGET_X(x) ADJUST_CAMERA(3, 0, x)
#define SET_CAMERA_TARGET_Y(y) ADJUST_CAMERA(4, 0, y)
#define SCROLL_SPEED_X(speed) ADJUST_CAMERA(5, 0, speed)
#define SCROLL_SPEED_Y(speed) ADJUST_CAMERA(6, 0, speed)
#define SET_CAMERA_LEFT(x) ADJUST_CAMERA(11, 0, x)
#define SET_CAMERA_RIGHT(x) ADJUST_CAMERA(12, 0, x)
#define SET_CAMERA_TOP(y) ADJUST_CAMERA(13, 0, y)
#define SET_CAMERA_BOTTOM(y) ADJUST_CAMERA(14, 0, y)
#define STOP_CAMERA() ADJUST_CAMERA(16, 0, 0)
#define RESUME_CAMERA() ADJUST_CAMERA(17, 0, 0)

// 0x06, BG1 に gBgGraphics の1枚絵を表示する (bg: BG_CS_* など)
#define BG_IMAGE(bg, mode, work) SCRIPT_CMD(0x06, bg, mode, work)
#define SHOW_BG_IMAGE(bg) BG_IMAGE(bg, BG_IMAGE_SHOW, 0)  // 8bpp
#define HIDE_BG_IMAGE() BG_IMAGE(0, BG_IMAGE_HIDE, 0)
#define SHOW_BG_IMAGE_SCROLL(bg) BG_IMAGE(bg, BG_IMAGE_SHOW_SCROLL, 0)  // 8bpp, 縦長の絵を下から表示する
#define WAIT_BG_IMAGE_SCROLL(bg) BG_IMAGE(bg, BG_IMAGE_WAIT_SCROLL, 0)  // SHOW_BG_IMAGE_SCROLL の絵を上までスクロールし終わるまで待つ
#define BACKDROP_COLOR(color) BG_IMAGE(0, BG_IMAGE_BACKDROP, color)
#define SHOW_BG_IMAGE_4BPP(bg) BG_IMAGE(bg, BG_IMAGE_SHOW_4BPP, 0)

// 0x07
#define RESUME(a) SCRIPT_CMD(0x07, a, 0, 0)

// 0x08
#define WAIT_VM_FLAG(set, bits) SCRIPT_CMD(0x08, set, 0, bits)
#define WAIT_VM_FLAG_SET(bit) WAIT_VM_FLAG(1, 1 << (bit))    // VM.active の bit がセットされるまで待つ
#define WAIT_VM_FLAG_CLEAR(bit) WAIT_VM_FLAG(0, 1 << (bit))  // VM.active の bit がクリアされるまで待つ

// 0x09
#define LOCK_INPUT() SCRIPT_CMD(0x09, 0, 0, 0)     // プレイヤーの入力を止める
#define RELEASE_INPUT() SCRIPT_CMD(0x09, 1, 0, 0)  // 入力への干渉をやめる
#define FORCE_KEY_INPUT(input) SCRIPT_CMD(0x09, 2, 0, input)

// 0x0B
#define SPAWN(slot, tmpl) SCRIPT_CMD(0x0B, slot, 0, SCRIPT_PTR(ScriptActorTemplate, &(tmpl)))
#define SPAWN_NO_GROUNDING(slot, tmpl) SCRIPT_CMD(0x0B, slot, 1, SCRIPT_PTR(ScriptActorTemplate, &(tmpl)))  // スロット0のゼロでも地面に合わせない

// 0x0C
#define ENTITY_CONTROL(slot, attr, val) SCRIPT_CMD(0x0C, slot, attr, val)
#define SET_ENTITY_COORDS(slot, coord) ENTITY_CONTROL(slot, 0, SCRIPT_PTR(Coords32, &(coord)))
#define TURN_LEFT(slot) ENTITY_CONTROL(slot, 2, 0)
#define TURN_RIGHT(slot) ENTITY_CONTROL(slot, 2, 1)
#define HIDE_ENTITY(slot) ENTITY_CONTROL(slot, 4, 0)
#define SHOW_ENTITY(slot) ENTITY_CONTROL(slot, 5, 0)
#define DESTROY_ENTITY(slot) ENTITY_CONTROL(slot, 6, 0)
#define DETACH_ENTITY(slot) ENTITY_CONTROL(slot, 7, 0)

// 0x0D
#define ACTOR_SIGNAL(slot, bit, val) SCRIPT_CMD(0x0D, slot, 1 << (bit), val)     // VM.actors[slot] の合図 (ScriptActor.signals) の bit を立てる / 下ろす
#define SIGNAL_BOSS_INTRO(slot) SCRIPT_CMD(0x0D, slot, BOSS_SIGNAL_INTRO, TRUE)  // ボスに登場演出で動き出す合図を出す
#define SIGNAL_BOSS_DEATH(slot) SCRIPT_CMD(0x0D, slot, BOSS_SIGNAL_DEATH, TRUE)  // ボスに撃破演出を進める合図を出す
#define GAME_FLAG(flag, val) SCRIPT_CMD(0x0D, 0, flag, CMD_FLAG_GAME | (val))

// 0x0F
#define LOOK_AT(slot, target) SCRIPT_CMD(0x0F, slot, target, 0)  // VM.actors[slot] を VM.actors[target] の方へ向かせる

// 0x10
#define EMERGENCY_ON() SCRIPT_CMD(0x10, 0, 0, 0)
#define EMERGENCY_OFF() SCRIPT_CMD(0x10, 1, 0, 0)

// 0x11
#define QUAKE(a, b, c) SCRIPT_CMD(0x11, a, b, c)
#define START_QUAKE(magnitude) QUAKE(0, 0, magnitude)  // STOP_QUAKE まで揺らし続ける
#define STOP_QUAKE() QUAKE(1, 0, 0)
#define ADD_QUAKE(n) QUAKE(2, 0, n)  // 1 回分の揺れを足す (AppendQuake)

// 0x12, VM.actors[slot] の位置から (px, py) ずらしたところに吹き出しを出す
#define EMOTION_BUBBLE(slot, px, py, kind) SCRIPT_CMD(0x12, slot, px, (u16)(kind) | ((u32)(u16)(py) << 16))

// 0x13
#define SCROLL_TEXT(mode, string, scrollEnd) SCRIPT_CMD(0x13, mode, string, scrollEnd)

// 0x14
#define START_TRANSITION(transition) SCRIPT_CMD(0x14, transition, 0, 0)
#define WAIT_TRANSITION_END() START_TRANSITION(0)
#define FADE_IN() START_TRANSITION(TRANSITION_IN)
#define FADE_OUT() START_TRANSITION(TRANSITION_OUT)
#define FADE_IN_FROM_WHITE() START_TRANSITION(TRANSITION_IN | TRANSITION_WHITE)
#define FADE_OUT_TO_WHITE() START_TRANSITION(TRANSITION_OUT | TRANSITION_WHITE)
#define Z_WIPE_IN() START_TRANSITION(TRANSITION_IN | TRANSITION_Z)
#define Z_WIPE_OUT() START_TRANSITION(TRANSITION_OUT | TRANSITION_Z)

// 0x15, string (src/data/strings) の文字列を PRINT_STRING_END まで表示する
#define PRINT_STRING(x, y, string) SCRIPT_CMD(0x15, x, y, (u16)(string))
#define PRINT_STRING_END() SCRIPT_CMD(0x15, 0, 0, 0)

// 0x16
#define INDICATOR(a, b, c) SCRIPT_CMD(0x16, a, b, c)
#define WAIT_INDICATOR_END() INDICATOR(0, 0, 0)
#define SHOW_MISSION_START() INDICATOR(1, 0, 0)        // ミッション中なら MISSION START, 残機の表示を出す (フリーランでは残機だけ)
#define SHOW_MISSION_START_VOICE() INDICATOR(1, 2, 0)  // SHOW_MISSION_START と同じだが, 効果音の代わりにボイスを流す
#define FAILED_OR_GAMEOVER_INDICATOR() INDICATOR(2, 0, 0)
#define WARNING_INDICATOR() INDICATOR(4, 0, 0)

// 0x17
#define PRINT_MESSAGE(type, text) SCRIPT_CMD(0x17, 0, type, text)
#define MESSAGE(text) SCRIPT_CMD(0x17, 1, 0, text)
#define MESSAGE_CHOICE(text) SCRIPT_CMD(0x17, 1, 1, text)  // 選択肢つき
#define WAIT_MSGBOX_END() SCRIPT_CMD(0x17, 2, 0, 0)
#define WAIT_MSGBOX_CHOICE() SCRIPT_CMD(0x17, 2, 1, 0)                   // 閉じるか選択肢の入力待ちになるまで待つ
#define SET_PENDING_MESSAGE(slot, text) SCRIPT_CMD(0x17, 3, slot, text)  // あとで出す台詞を VM.pendingMsgIDs[slot] に取っておく (ボス戦でゼロがやられたときの台詞など)
#define SHOW_PENDING_MESSAGE(slot) SCRIPT_CMD(0x17, 5, slot, 0)          // 取っておいた台詞があれば出して枠を空にする
#define CLEAR_PENDING_MESSAGE(slot) SCRIPT_CMD(0x17, 6, slot, 0)
#define KILL_MESSAGE() SCRIPT_CMD(0x17, 7, 0, 0)

// 0x18
#define PLAY_BGM(song) SCRIPT_CMD(0x18, 0, 0, song)
#define STOP_BGM() SCRIPT_CMD(0x18, 1, 0, 0)
#define WAIT_BGM_END() SCRIPT_CMD(0x18, 2, 0, 0)

// 0x19
#define PLAY_SE(se) SCRIPT_CMD(0x19, 0, 0, se)
#define STOP_SE(se) SCRIPT_CMD(0x19, 1, 0, se)
#define FADEOUT_SE(duration, se) SCRIPT_CMD(0x19, 2, duration, se)

// 0x1A
#define ZERO_CONTROL(a, b, c) SCRIPT_CMD(0x1A, a, b, c)
#define HOLD_ZERO_POSITION() ZERO_CONTROL(0, 0, 0)     // ゼロを今の位置に止める
#define RELEASE_ZERO_POSITION() ZERO_CONTROL(1, 0, 0)  // HOLD_ZERO_POSITION を解く
#define START_TALK() ZERO_CONTROL(2, 0, 0)
#define END_TALK() ZERO_CONTROL(3, 0, 0)
#define ZERO_TELEPORT_POSE() ZERO_CONTROL(4, 0, 0)  // 転送の前の仁王立ち
#define TELEPORT_ZERO_OUT() ZERO_CONTROL(5, 0, 0)   // ゼロを転送で消す
#define TELEPORT_ZERO_IN() ZERO_CONTROL(6, 0, 0)    // ゼロを転送で出す
#define WAIT_ZERO_GROUNDED() ZERO_CONTROL(7, 0, 0)  // ゼロが地上の状態に戻るまで待つ
#define WAIT_ZERO_IDLE() ZERO_CONTROL(8, 0, 0)      // ゼロが地上で待機 (GROUND_IDLE) になるまで待つ
#define WALK_TO(x) ZERO_CONTROL(9, 0, x)
#define ENTER_CYBERSPACE() ZERO_CONTROL(11, 0, 0)
#define SABER_ONLY() ZERO_CONTROL(12, 0, 0)  // メインとサブの武器をどちらもゼットセイバーにする
#define RESET_SATELLITE_ELF() ZERO_CONTROL(13, 0, 0)

// 0x1B
#define STAGE_GIMMICK(a, b, c) SCRIPT_CMD(0x1B, a, b, c)
#define RESET_WORLD(layout) STAGE_GIMMICK(0, layout, 0)   // World_Reset でステージを作り直す
#define SET_STAGE_STATE(n, val) STAGE_GIMMICK(1, n, val)  // gWorld.state[n] を書き換える

// 0x1C
#define SPAWN_CONTROL(a, b, c) SCRIPT_CMD(0x1C, a, b, c)
#define DISABLE_SPAWN() SPAWN_CONTROL(0, 0, 0)  // SpawnPoint からの自動の出現を止める
#define ENABLE_SPAWN() SPAWN_CONTROL(1, 0, 0)
#define SET_SPAWN_TOP(y) SPAWN_CONTROL(2, 0, y)     // この Y より上の SpawnPoint からは出さない
#define SET_SPAWN_BOTTOM(y) SPAWN_CONTROL(3, 0, y)  // この Y より下の SpawnPoint からは出さない

// 0x1D
#define HITBOX_CONTROL(a, b, c) SCRIPT_CMD(0x1D, a, b, c)
#define SWEEP_ENEMIES() HITBOX_CONTROL(0, 0, 0)  // 敵の Entity を全て消し続ける
#define STOP_SWEEP() HITBOX_CONTROL(1, 0, 0)
#define DISABLE_HITBOXES() HITBOX_CONTROL(2, 0, 0)
#define ENABLE_HITBOXES() HITBOX_CONTROL(3, 0, 0)

// 0x1E
#define LOCK_MENU() SCRIPT_CMD(0x1E, 0, 0, 0)
#define UNLOCK_MENU() SCRIPT_CMD(0x1E, 1, 0, 0)

// 0x1F
#define CUTSCENE_START(cutscene) SCRIPT_CMD(0x1F, 0, cutscene, 0)  // ここから CUTSCENE_END までがカットシーン
#define CUTSCENE_END() SCRIPT_CMD(0x1F, 1, 0, 0)                   // 初めて見たカットシーンならここで見たフラグが立つ

// 0x20, 汎用的なグラフィック (戦闘エフェクト, 吹き出し, 数字, エレメントエフェクト) を読み込む
#define LOAD_COMMON_GRAPHICS() SCRIPT_CMD(0x20, 0, 0, 0)

// 0x22
#define START_RESULT_SCREEN() SCRIPT_CMD(0x22, 0, 0, 0)
#define WAIT_RESULT_SCREEN_END() SCRIPT_CMD(0x22, 1, 0, 0)

// 0x23
#define GOODLUCK(val) SCRIPT_CMD(0x23, val, 0, 0)

// 0x24
#define STOP_TIME_ELF() SCRIPT_CMD(0x24, 0, 0, 0)

// 0x25, 大きな1枚絵を使った (静止していない) ムービーを再生する
#define PLAY_MOVIE(id) SCRIPT_CMD(0x25, id, 0, 0)
#define PLAY_FIND_SPACECRAFT_MOVIE(step) PLAY_MOVIE(MOVIE_FIND_SPACECRAFT + (step))      // プロローグで落ちてきた宇宙船を発見したとき
#define PLAY_OMEGA_ZERO_APPEAR_MOVIE(step) PLAY_MOVIE(MOVIE_OMEGA_ZERO_APPEAR + (step))  // オリジナルゼロが出てきたとき
#define PLAY_BRAIN_CONTROL_MOVIE(step) PLAY_MOVIE(MOVIE_BRAIN_CONTROL + (step))          // 後半の4ミッションを終えた後, オメガによる洗脳が始まるとき

// 0xFF
#define END() SCRIPT_CMD(0xFF, 0, 0, 0)

#endif  // __INCLUDE_SCRIPT_MACROS_H__
