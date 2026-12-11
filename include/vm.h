#ifndef __INCLUDE_VM_H__
#define __INCLUDE_VM_H__

#include "camera.h"
#include "gba/types.h"
#include "input_bits.h"
#include "types.h"

#define SCRIPT_ACTOR_COUNT 12

// vm.transition, IN か OUT に WHITE か Z を組み合わせる (どちらも無ければ黒を通す)
#define TRANSITION_NONE 0
#define TRANSITION_IN (1 << 0)     // 見えない状態から画面を出す
#define TRANSITION_OUT (1 << 1)    // 画面を消していく (VM_StepTransition は見ず, IN でない印として立てる)
#define TRANSITION_WHITE (1 << 2)  // 黒ではなく白を通す, 黒の倍の 64 フレームかけて変わる
#define TRANSITION_Z (1 << 3)      // Z マークを作りながらのワイプ, OUT なら終わると真っ黒になる

// vm.emergency
#define EMERGENCY_END (1 << 14)      // このフラグが立っている時は、次に赤の強さが0になるタイミングで緊急事態エフェクトを終了する
#define EMERGENCY_ENABLED (1 << 15)  // 緊急事態エフェクト が有効かどうか

// ScriptCmd.bgImage.mode
#define BG_IMAGE_SHOW 0         // 8bpp の 1 枚絵を表示する
#define BG_IMAGE_HIDE 1         // 1 枚絵を消して BG0 に戻す
#define BG_IMAGE_SHOW_TALL 2    // 2 画面分の縦長の 8bpp の絵を下端から表示する (不使用)
#define BG_IMAGE_SHOW_SCROLL 3  // 縦長の 8bpp の絵を下側から表示する
#define BG_IMAGE_WAIT_SCROLL 4  // 縦長の絵を上端までスクロールし終わるまで待つ
#define BG_IMAGE_BACKDROP 5     // 背景色を変える
#define BG_IMAGE_SHOW_4BPP 6    // 4bpp の 1 枚絵を表示する

// ScriptCmd.flag.mode
#define CMD_FLAG_SET (1 << 0)   // 立てる (無ければ下ろす)
#define CMD_FLAG_GAME (1 << 1)  // gRunProgress の進行フラグを操作する (無ければ ScriptActor.signals)

// ScriptCmd.scroll.mode
#define SCROLL_MODE_INIT 0     // BG0 を表示してスクロール量を 0 に戻す
#define SCROLL_MODE_RECAP 1    // 左端から 4 フレームに 1 ピクセルずつ流す (プロローグのあらすじ)
#define SCROLL_MODE_CREDITS 2  // 少し右から 2 フレームに 1 ピクセルずつ流す (スタッフロール)

// ScriptCmd.movie.step, ムービーの番号に段階を足して使う
#define MOVIE_FIND_SPACECRAFT 0    // プロローグで落ちてきた宇宙船を見つけたとき
#define MOVIE_OMEGA_ZERO_APPEAR 3  // オリジナルゼロが出てきたとき
#define MOVIE_BRAIN_CONTROL 6      // 後半の 4 ミッションを終えた後, オメガによる洗脳が始まるとき
#define MOVIE_SETUP 0              // 絵を読み込む
#define MOVIE_PLAY 1               // 終わるまで再生する
#define MOVIE_END 2                // BG0 の表示に戻す

// ScriptActor.signals のうち, ボスが共通の意味で使うビット (ほかのビットや, ボス以外の登場者のビットの意味は受け取る側ごとに違う)
#define BOSS_SIGNAL_INTRO (1 << 0)  // 登場演出で動き出す (名乗る, 構えるなど)
#define BOSS_SIGNAL_DEATH (1 << 7)  // 撃破演出を進める (爆発して消えるなど)

// vm.areaChange
#define AREA_CHANGE_DOOR (1 << 0)        // 扉をくぐっている
#define AREA_CHANGE_TELEPORTER (1 << 1)  // ファントムの転送装置で転送している

// vm.active
#define VM_ACTIVE (1 << 0)  // 現在実行しているスクリプトがあることを示すフラグ, = VM_SetScript で セットされ、 VM_RunScript でコマンドが終端まで実行されるとクリアされるフラグ
#define VM_FLAG1 (1 << 1)

/**
 * @brief src/stage/<stage>/script.c のスクリプトのコマンド (書くときは script_macros.h のマクロを使う)
 * @note 基本的に コマンド はこの ScriptCmd のことを指し、　スクリプト (または ゲームスクリプト) は ScriptCmd の配列(コマンド列) のことを指す
 * @sa gVMCommands
 */
typedef union {
  struct ScriptCmdCommon {
    u8 op;      // 0x0, コマンドID (e.g. spawn => 11)
    u8 status;  // 0x1
    s16 val2;   // 0x2
    u32 work;   // 0x4, コマンドハンドラ用の汎用データ コマンドによって用途が異なる
  } c;

  struct {       // ScriptCmd_Spawn
    u8 op;       // 0x0, 11
    u8 slot;     // 0x1, gStageRun.vm.actors の idx
    s16 val2;    // 0x2, ???
    void* tmpl;  // 0x4, ScriptActorTemplate*
  } spawn;
  struct {      // ScriptCmd_BgImage
    u8 op;      // 0x0, 6
    u8 bg;      // 0x1, gBgGraphics と gBgMapOffsets の番号 (BG_CS_* など)
    s16 mode;   // 0x2, BG_IMAGE_*
    u32 color;  // 0x4, BG_IMAGE_BACKDROP で使う背景色
  } bgImage;
  struct {    // ScriptCmd_PlayMovie
    u8 op;    // 0x0, 37
    u8 step;  // 0x1, ムービーの番号 (MOVIE_FIND_SPACECRAFT など) + 段階 (MOVIE_SETUP など)
  } movie;
  struct {     // ScriptCmd_SetFlag
    u8 op;     // 0x0, 13
    u8 slot;   // 0x1, gStageRun.vm.actors の idx
    s16 val;   // 0x2, CMD_FLAG_GAME のときは進行フラグの番号, そうでなければ ScriptActor.signals のビットマスク
    u32 mode;  // 0x4, CMD_FLAG_*
  } flag;
  struct {       // ScriptCmd_Emergency
    u8 op;       // 0x0, 16
    u8 op2;      // 0x1, 0: emergency_on, 1: emergency_off
    s16 _;       // 0x2, 不使用
    u32 offset;  // 0x4, emergency_on で 赤フェードの強さの初期値を指定するためのものだが、ゲーム中では0以外が渡されることはない
  } emergency;
  struct {     // ScriptCmd_EmotionBubble
    u8 op;     // 0x0, 18
    u8 slot;   // どの ScriptActor に対して出すか
    s16 px;    // 吹き出しを出すX座標, = idxで指定した ScriptActor の (左上?の) 座標からのピクセル単位のオフセット
    u16 kind;  // 吹き出しの種類
    s16 py;    // 吹き出しを出すY座標 = idxで指定した ScriptActor の (左上?の) 座標からのピクセル単位のオフセット
  } emotion;
  struct {          // ScriptCmd_ScrollText
    u8 op;          // 0x0, 19
    u8 mode;        // 0x1, SCROLL_MODE_*
    s16 string;     // 0x2, 流す文字列の StringID
    u32 scrollEnd;  // 0x4, VM.textScroll がこのピクセル数に達したら終わる
  } scroll;
} ScriptCmd;  // 8 bytes
static_assert(sizeof(ScriptCmd) == 8);

// spawn コマンドで生成する Entity の種類と初期位置
typedef struct ScriptActorTemplate {
  u8 kind[4];       // 0x00, どの Entity か, [0]: Entity.kind, [1]: Entity.id, [2], [3]: Entity.work[0], Entity.work[1]
  Coords32 coords;  // 0x04
  s8 xflip;         // 0x0C
  s8 yflip;         // 0x0D
} ScriptActorTemplate;
static_assert(sizeof(ScriptActorTemplate) == 16);

// spawn　コマンド によって (ハンドラ ScriptCmd_Spawn) 生成された Entity を管理する構造体
typedef struct ScriptActor {
  Entity* entity;  // 0x00
  Entity* lookAt;  // 0x04, この Entity が向く相手 (SetLookAt コマンドで入れる)
  u8 unk_08;       // 0x08
  u8 signals;      // 0x09, スクリプトから登場者への合図, ビットの意味は受け取る Entity ごとに違う (ボス共通のものは BOSS_SIGNAL_*)
  u16 unk_0A[3];   // 0x0A
} ScriptActor;
static_assert(sizeof(ScriptActor) == 16);

// フィールドスクリプト実行VM
typedef struct VM {
  u8 unk_000;                              // 0x000
  u8 unk_001;                              // 0x001
  u8 active;                               // 0x002, bit0: ?,, bit1: cmd08 で フラグでフラグのセット or クリア を待機できる, bit2..7: bit1と同じだが不使用
  u8 eventID;                              // 0x003
  u16 areaChange;                          // 0x004, AREA_CHANGE_*, ゼロが扉や転送装置でエリアを移っている間に立つ
  u16 textScroll;                          // 0x006, ScriptCmd_ScrollText で文字列を流したピクセル数
  ScriptCmd* start;                        // 0x008, コマンド列の開始地点
  ScriptCmd* pc;                           // 0x00C, コマンド列の現在地点
  ScriptActor actors[SCRIPT_ACTOR_COUNT];  // 0x010, スクリプトの場面の登場者
  s32 time;                                // 0x0D0, Frame count from VM_Init
  u32 wait;                                // 0x0D4, waitコマンドで設定する待機時間
  Camera camera;                           // 0x0D8
  u32 transition;                          // 0x144, bit0..15: transition flags, bit16..31: transition parameter
  InputBits forcedKey;                     // 0x148
  u16 unk_14a;                             // 0x14A
  u16 emergency;                           // 0x14C, 緊急事態に画面が赤くなるエフェクト (bit0..7: intensity, bit8..13: unused?, bit14: temporary, bit15: enabled)
  u16 magnitude;                           // 0x14E, 0xFFにするほど揺れが強い
  union {
    u32 raw;
    s16 n;  // strings.s
    u8 x;
    u8 y;
  } string;                // 0x150, ((string_id << 16) | (y << 8) | x)
  Entity* indicator;       // 0x154, ステージへオペレータに転送されたとき(もしくはミッション開始時に)右下に出てくる "Z x 9" や `MISSION START`などのオーバーレイ
  SoundIDu32 bgm;          // 0x158
  MsgID pendingMsgIDs[2];  // 0x15C, あとで 1 度だけ出すテキストを取っておく枠 (空は 0xFFFF), ボス戦でゼロがやられたときのボスの台詞, 水没した図書館のデータの本文など
  Coords32 forceCoord;     // 0x160, 0xFFFFFFFF以外に設定するとそこにゼロが瞬間移動 & 座標固定される(侵入可能エリアなら死)
} VM;                      // 360 bytes
static_assert(sizeof(VM) == 360);

// ------------------------------------------------------------------------------------------------------------------------------------

typedef bool32 (*ScriptCmdHandler)(VM*);

extern const ScriptCmdHandler gVMCommands[38];

void VM_SetScript(VM* vm, const ScriptCmd* script);
bool32 VM_Update(VM* vm);
void VM_Init(VM* vm, u32 stageID);
void VM_Render(VM*);
void VM_Exit(VM*);
void VM_SetScriptWithEntity(VM* vm, const ScriptCmd* script, Entity* e);
void VM_DeleteEntity(u8 n);

#endif  // __INCLUDE_VM_H__
