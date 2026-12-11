#ifndef __INCLUDE_GAME_MINIGAME_H__
#define __INCLUDE_GAME_MINIGAME_H__

#include "gba/gba.h"
#include "phantom_icon.h"
#include "renderer.h"

// ミニゲームの番号, SystemSaveData.minigameHiscores の添字
enum MinigameId {
  MINIGAME_ZERO = 0,
  MINIGAME_CIEL = 1,
  MINIGAME_COPY_X = 2,
  MINIGAME_HARPUIA = 3,
  MINIGAME_FEFNIR = 4,
  MINIGAME_LEVIATHAN = 5,
  MINIGAME_PHANTOM = 6,
  MINIGAME_COUNT,
};

// コピーエックスのミニゲームの属性, パネルの種類とコピーエックスの弾の属性に使う
// 弾は 1 つ前の属性のパネルを壊せる (炎は氷を, 雷は炎を, 氷は雷を)
enum CopyXMinigameElement {
  CXMG_FLAME,
  CXMG_THUNDER,
  CXMG_ICE,
};

// ゼロのミニゲーム (メルネットたたき) の状態
typedef struct ZeroMinigameState {
  s16 timer;              // 0x00, Phase0 や Exit の待ちで減らし, Phase1 では毎フレーム増やして敵や物を出す間隔に使う
  u8 unk_02[2];           // 0x02
  s16 phase;              // 0x04, gZeroMinigamePhases の idx, 2 はゲームが終わった後
  s16 step;               // 0x06, 今の phase や Exit の中の進み, phase を進めると 0 に戻す
  u16 unk_08;             // 0x08
  u16 unk_0a;             // 0x0A
  u8 life;                // 0x0C, ゼロが攻撃を受けると減り, 0 になるとゼロが倒れる
  bool8 scrollWrapped;    // 0x0D, このフレームで横スクロールが 960 ピクセル戻ったか
  u16 spawned;            // 0x0E, 出したメルネットの数, 10 体ごとに 1 体は硬いメルネットにする
  struct Entity* alert;   // 0x10, 始まりと終わりに出すテロップ (CreateTelop)
  struct Entity* player;  // 0x14, 操作するゼロ (CreateZeroMini)
  s32 elapsed;            // 0x18, Phase1 に入ってからのフレーム数
  s32 unk_1c;             // 0x1C
  s32 unk_20;             // 0x20
  s32 unk_24;             // 0x24
  u16 unk_28;             // 0x28
  u16 unk_2a;             // 0x2A
  s32 unk_2c;             // 0x2C
  s32 scrollX;            // 0x30, 横スクロールの位置, PIXEL(960) を超えると PIXEL(960) 戻す
  s32 unk_34;             // 0x34
  u16 score;              // 0x38
  bool16 newHiscore;      // 0x3A, ハイスコアを超えたか, 超えた最初のフレームだけ音を鳴らす
  s32 hiscore;            // 0x3C, score がこれを超えると更新し, Exit でセーブデータのハイスコアを超えていれば記録する
  u8 unk_40[192];         // 0x40
} ZeroMinigameState;
static_assert(sizeof(ZeroMinigameState) == 256);

// シエルのミニゲーム「じゅえるイロイロ」の状態 (名前は攻略本より)
typedef struct CielMinigameState {
  struct Entity* scoreDisplay;  // 0x00, displayScore を出すスコアの表示 (CreateCielScore), 始まる前はハイスコアを点滅させる
  u8 phase;                     // 0x04, ゲームの進み, 3 が遊んでいる間で, 4 以降はゲームが終わった後
  u8 unk_05;                    // 0x05, 1 だとカーソルがピンクになる, 0 以外を入れる所は見つかっていない
  u16 bgScroll;                 // 0x06, 背景を斜めに流す量 (1/256 ピクセル単位)
  u32 score;                    // 0x08, 99999 で止まる
  u32 displayScore;             // 0x0C, 表示するスコア, 遊んでいる間は score まで 1 ずつ数え上げる
  u16 spawnTimer;               // 0x10, spawnInterval まで数えると次のジュエルを列へ落とす
  u16 spawnInterval;            // 0x12
  u8 nextJewels[4];             // 0x14, 次に列へ落とすジュエルの色の待ち行列, [0] から使い, 空いた [3] に乱数で足す
  u8 dropJewels[5];             // 0x18, 列ごとに, これから落とすジュエルの色, 0xFF なら空き
  u8 boxJewels[5];              // 0x1D, 列ごとに, 下の箱へ入った箱と同じ色のジュエルの数
  u8 cursor;                    // 0x22, 選んでいる横棒の位置 (bars の添字), 十字キーで sCursorMoves をたどって動かす
  u8 unk_23;                    // 0x23
  u16 bars[10];                 // 0x24, あみだくじの横棒, 0xFF なら棒が無い
  u8 barJewels[10];             // 0x38, 横棒を渡っている最中のジュエルの数
  u8 startFreeEnemySlots;       // 0x42, 始めたときの Enemy の空きスロットの数, minFreeEnemySlots との差が難しさの段階
  u8 minFreeEnemySlots;         // 0x43, ジュエルを列へ落とすのに要る Enemy の空きスロットの数, 難しくなるにつれて減る
  u16 fallSpeed;                // 0x44, ジュエルの落ちる速さ, 難しくなるにつれて上がる
  bool8 jewelSpawned;           // 0x46, 前に列へ落としたジュエルが出たか, 立っていると次のジュエルを落とす
  u8 misses;                    // 0x47, 違う色の箱へ入ったジュエルの数
  u8 shownMisses;               // 0x48, 右上の MISS の欄に描いた misses
  u8 timer;                     // 0x49, phase ごとの待ちのフレーム数
  bool8 newHiscore;             // 0x4A, displayScore がハイスコアを超えたか, 超えた最初のフレームだけ音を鳴らす
  u8 blinkTimer;                // 0x4B, 始まる前にハイスコアを点滅させるためのフレーム数
  u8 unk_4c[180];               // 0x4C
} CielMinigameState;
static_assert(sizeof(CielMinigameState) == 256);

// コピーエックスのミニゲームの状態, 0x0C..0x1F はハルピュイアのミニゲームと同じ使い方 (projectile/minigame_copyx_harpuia.c が両方で使う)
typedef struct CopyXMinigameState {
  s16 timer;             // 0x00, Phase0 や Exit の待ちで減らし, Phase1 では毎フレーム増やして敵や物を出す間隔に使う
  s16 spawnInterval;     // 0x02, パネルを流す間隔のフレーム数, 流した数 (waves) が増えると短くなる
  s16 phase;             // 0x04, sCopyXMinigamePhases の idx, 2 はゲームが終わった後
  s16 step;              // 0x06, 今の phase や Exit の中の進み, phase を進めると 0 に戻す
  u8 unk_08[4];          // 0x08
  u8 life;               // 0x0C, 攻撃を受けると減る, プレイヤーの Player.mg.copyx.life に写して表示する
  bool8 scrollWrapped;   // 0x0D
  bool16 newHiscore;     // 0x0E, ハイスコアを超えたか, 超えた最初のフレームだけ音を鳴らす
  struct Entity* alert;  // 0x10, 始まりと終わりに出すテロップ (CreateTelop)
  u8 unk_14[4];          // 0x14
  s32 elapsed;           // 0x18, Phase1 に入ってからのフレーム数
  s32 defeated;          // 0x1C, 壊した的の数
  u32 waves;             // 0x20, 流したパネルの数
  s32 hiscore;           // 0x24, スコア (defeated) がこれを超えると更新し, Exit でセーブデータのハイスコアを超えていれば記録する
  u8 unk_28[216];        // 0x28
} CopyXMinigameState;
static_assert(sizeof(CopyXMinigameState) == 256);

// ハルピュイアのミニゲーム (とりでキルキル) の状態
typedef struct HarpuiaMinigameState {
  s16 timer;                   // 0x00, Phase0 や Exit の待ちで減らし, Phase1 では毎フレーム増やして敵や物を出す間隔に使う
  u8 unk_02[2];                // 0x02
  s16 phase;                   // 0x04, 2 はゲームが終わった後
  s16 step;                    // 0x06, 今の phase や Exit の中の進み, phase を進めると 0 に戻す
  u8 unk_08[4];                // 0x08
  u8 life;                     // 0x0C, 攻撃を受けると減る
  bool8 scrollWrapped;         // 0x0D, このフレームで横スクロールが 960 ピクセル戻ったか, 画面上のものも同じだけ戻す
  u16 crystals;                // 0x0E, 取ったエネルギー結晶の数
  struct Entity* alert;        // 0x10, 始まりに出すテロップ (CreateTelop)
  struct Entity* player;       // 0x14, 操作するハルピュイア (CreatePlayerHarpuia)
  s32 elapsed;                 // 0x18, Phase1 に入ってからのフレーム数
  s32 defeated;                // 0x1C, 倒した敵の数
  struct Entity* mellnets[2];  // 0x20, 出ているメルネット, 空いている枠にだけ出す
  u16 mellnetTimers[2];        // 0x28, メルネットを消すまでの残りフレーム数
  s32 unk_2c;                  // 0x2C
  s32 scrollX;                 // 0x30, 横スクロールの位置, PIXEL(960) を超えると PIXEL(960) 戻す
  s32 scrollSpeed;             // 0x34, 横スクロールの速さ, 毎フレーム UI の中心 (GameState.unk_0dc4) とスクロール位置に足す
  u16 hits;                    // 0x38, ハルピュイアの攻撃が当たった回数, スコアは crystals * 3 + hits * 5
  bool16 newHiscore;           // 0x3A, ハイスコアを超えたか, 超えた最初のフレームだけ音を鳴らす
  s32 hiscore;                 // 0x3C, スコアがこれを超えると更新し, Exit でセーブデータのハイスコアを超えていれば記録する
  u8 unk_40[192];              // 0x40
} HarpuiaMinigameState;
static_assert(sizeof(HarpuiaMinigameState) == 256);

// ファーブニルのミニゲームの状態
typedef struct FefnirMinigameState {
  u8 phase;                  // 0x00, gFefnirMinigamePhases の idx
  u8 step;                   // 0x01, 今の phase の中の進み, phase を進めると 0 に戻す
  u8 unk_02;                 // 0x02
  u8 unk_03;                 // 0x03
  struct Entity* cargos[4];  // 0x04, 守る荷物 (CarryArm の work[0] == 1), キャリーアームに持ち去られると NULL になる
  struct Entity* alert;      // 0x14, 始まりと終わりに出すテロップ (CreateTelop)
  u16 input;                 // 0x18, Phase1 の間だけ gInput[0].held を写す, ほかの phase では 0
  u16 pressed;               // 0x1A, Phase1 の間だけ gInput[0].pressed を写す, ほかの phase では 0
  s32 timer;                 // 0x1C, 待ちのフレーム数
  s32 score;                 // 0x20
  s32 prevScore;             // 0x24, 前のフレームの score, 変わったら音を鳴らす
  s32 hiscore;               // 0x28
  bool8 newHiscore;          // 0x2C, ハイスコアを超えたか, 超えた最初のフレームだけ別の音を鳴らす
  u8 spawnTimer;             // 0x2D, 次のキャリーアームを出すまでのフレーム数
  u8 waves;                  // 0x2E, キャリーアームを出した回数 (255 で止まる), 多いほど出す間隔が短くなる
  bool8 cargoLost;           // 0x2F, 荷物が 1 つでも持ち去られたか, 立つとそれ以降スコアが増えない
  u8 unk_30[208];            // 0x30
} FefnirMinigameState;
static_assert(sizeof(FefnirMinigameState) == 256);

// レヴィアタンのミニゲーム (さかなツクツク) の状態
typedef struct LeviathanMinigameState {
  u8 phase;               // 0x00, gLeviathanMinigamePhases の idx
  u8 step;                // 0x01, 今の phase の中の進み, phase を進めると 0 に戻す
  u8 unk_02;              // 0x02
  u8 unk_03;              // 0x03
  struct Entity* player;  // 0x04, 操作するレヴィアタン (CreatePlayerLeviathan)
  struct Entity* alert;   // 0x08, 始まりと終わりに出すテロップ (CreateTelop)
  struct Entity* crab;    // 0x0C, 海底を歩くカニ, いなくなったらすぐに次を出す
  u16 input;              // 0x10, Phase1 の間だけ gInput[0].held を写す, ほかの phase では 0
  u16 pressed;            // 0x12, Phase1 の間だけ gInput[0].pressed を写す, ほかの phase では 0
  u16 spawnInterval;      // 0x14, 表 (sSpawnKinds, Phase1 以外は sCreatureKinds) から引いた種類を出す間隔のフレーム数
  u16 spawnTimer;         // 0x16, 次に表から引いた種類を出すまでのフレーム数
  u16 sharksealInterval;  // 0x18, Phase1 でシャークシールを出す間隔のフレーム数
  u16 sharksealTimer;     // 0x1A, 次にシャークシールを出すまでのフレーム数
  s32 combo;              // 0x1C, 続けて倒したメカニロイドの数, 逃がすか生き物を突くと 0 に戻る
  s32 timeLeft;           // 0x20, 残り時間のフレーム数, メカニロイドを倒すと増え, 生き物を突くと減る
  s32 score;              // 0x24
  s32 prevScore;          // 0x28, 前のフレームの score, 変わったら音を鳴らす
  s32 hiscore;            // 0x2C
  bool8 newHiscore;       // 0x30, ハイスコアを超えたか, 超えた最初のフレームだけ別の音を鳴らす
  u8 hitStop;             // 0x31, 敵を倒したときに全体の動きを止めるフレーム数
  u8 shellCombo;          // 0x32, メカ貝を出すまでのコンボ, 9 を超えるとメカ貝を出して 0 に戻る
  u8 timer;               // 0x33, 待ちのフレーム数
  bool8 timeUp;           // 0x34, 時間切れになったか, 立つとそれ以降は得点も時間も増えない
  u8 streak;              // 0x35, 生き物を突くまでに倒したメカニロイドの数, 倒したときの得点に掛ける
  u8 unk_36[202];         // 0x36
} LeviathanMinigameState;
static_assert(sizeof(LeviathanMinigameState) == 256);

// ファントムのミニゲームの状態
typedef struct PhantomMinigameState {
  u8 phase;                    // 0x00, gPhantomMinigamePhases の idx
  u8 step;                     // 0x01, 今の phase の中の進み, phase を進めると 0 に戻す
  u8 unk_02;                   // 0x02
  u8 unk_03;                   // 0x03
  s32 scrollX;                 // 0x04, 横スクロールの位置, PIXEL(240) を超えると PIXEL(240) 戻す
  struct Entity* phantom;      // 0x08, プレイヤーが操作するファントム
  struct Entity* alert;        // 0x0C, 始まりと終わりに出すテロップ (CreateTelop)
  u16 input;                   // 0x10, Phase1 の間だけ gInput[0].held を写す, ほかの phase では 0
  u16 pressed;                 // 0x12, Phase1 の間だけ gInput[0].pressed を写す, ほかの phase では 0
  s32 scrollDx;                // 0x14, このフレームの横スクロール量, 画面上のものの x に足して画面と一緒に流す
  s32 starY;                   // 0x18, 次に出す回る手裏剣の y, 前の手裏剣から乱数で上下させる
  s32 starDist;                // 0x1C, 前の回る手裏剣を出してから進んだ距離
  s32 starInterval;            // 0x20, 回る手裏剣を出す間隔の距離, 出すたびに短くなる
  s32 ironDist;                // 0x24, 前の鉄球を出してから進んだ距離
  s32 ironInterval;            // 0x28, 鉄球を出す間隔の距離, 出すたびに短くなる
  s16 starSpeed;               // 0x2C, 回る手裏剣の角速度, 時間とともに 0x200 まで上がる
  u8 unk_2e[2];                // 0x2E
  s32 scoreDist;               // 0x30, スコアに数えていない進んだ距離, PIXEL(16) 進むごとに 1 点
  s32 score;                   // 0x34
  s32 prevScore;               // 0x38, 前のフレームの score, 変わったら音を鳴らす
  s32 hiscore;                 // 0x3C
  s32 timer;                   // 0x40, 待ちのフレーム数
  PhantomIconSprite icons[3];  // 0x44, 残機の顔アイコン (CreatePhantomIcon), 残機の数だけ Update で描く
  Coords32 iconCoords[3];      // 0xA4, icons の座標
  Viewport iconViewport;       // 0xBC, icons を描くときに渡す Viewport, 中心も左上も 0 にして画面の座標のまま描く
  u8 starCount;                // 0xD4, 出した回る手裏剣の数
  u8 life;                     // 0xD5, ファントムが攻撃を受けると減る
  bool8 gameOver;              // 0xD6, 落ちたか残機が尽きた, 立つとファントムは倒れる
  bool8 newHiscore;            // 0xD7, ハイスコアを超えたか, 超えた最初のフレームだけ別の音を鳴らす
  u8 unk_d8[40];               // 0xD8
} PhantomMinigameState;
static_assert(sizeof(PhantomMinigameState) == 256);

// ミニゲームの状態, GameState.scene を MenuState などと共有する, 中身はミニゲームごとに違う
typedef union MinigameState {
  u8 raw[256];
  ZeroMinigameState zero;
  CielMinigameState ciel;
  CopyXMinigameState copyX;
  HarpuiaMinigameState harpuia;
  FefnirMinigameState fefnir;
  LeviathanMinigameState leviathan;
  PhantomMinigameState phantom;
} MinigameState;
static_assert(sizeof(MinigameState) == 256);

struct GameState;
typedef bool32 (*MinigameFunc)(struct GameState*);

void Scene_Minigame(struct GameState* g);

#endif  // __INCLUDE_GAME_MINIGAME_H__
