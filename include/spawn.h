#ifndef __INCLUDE_SPAWN_H__
#define __INCLUDE_SPAWN_H__

#include "constants/constants.h"
#include "enemy.h"
#include "gba/gba.h"
#include "types.h"

// SF は SpawnFlag の略 (名前変えるかも)
// SpawnTemplate.flag, SpawnedEntity.flag
#define SF_RESPAWN (1 << 0)  // 削除時にスポーン可能フラグを再び立てるフラグ
#define SF_FLAG_1 (1 << 1)   // ???
// カリング(画面外に出たEntityの削除)をしないフラグ, セーメラン, レミングルスの巣, 改造カードで出現するカモメ　に使用されている
// レミングルスの巣 の場合、 巣だけがカリングされて、出てきたレミングルスがカリングされないようにプレイヤーが動くと無限にレミングルスが生成されるので、それを防ぐ (あと単純に画面切り替えだけでレミングルスが湧くと流石にうざいと思った？)
// セーメラン の場合は、 Seimeran_Update で自前のカリング処理を行っている (カリング範囲の問題?)
// カモメ はなぜフラグ立ててるのか不明
#define SF_NO_CULLING (1 << 2)
#define SF_FLAG_3 (1 << 3)  // ??? (このフラグが立っている SpawnTemplate.flag はない)
#define SF_ZOMBIE (1 << 4)  // 不要なEntity (つまり カリング対象になった か mode[0]>=ENTITY_DIE) の場合に立てるフラグ(SpawnedEntity.flag で動的に立てるもの)

// SpawnTemplate.attr (SA_ = Spawn Attr)
#define SA_KNIGHT (1 << 0)        // キーナイト系(雑魚敵消去エルフ)の対象か
#define SA_MISSION_ONLY (1 << 1)  // ミッション中にだけ出す, ミッションを終えたステージ (フリーラン) では生成しない

// SpawnTemplate.virusID
enum VirusID {
  VIRUS_NONE = 0,
  VIRUS_BEETANK = (ENEMY_BEETANK - 29),  // = 1, カブタンク
  VIRUS_SWORDY = (ENEMY_SWORDY - 29),    // = 2, スウォーディン
  VIRUS_PUFFY = (ENEMY_PUFFY - 29),      // = 3, プクール
};

typedef u8 (*AreaChecker)(Coords32*);

// SpawnTemplate.kind, SpawnTemplate.id, SpawnTemplate.work0, SpawnTemplate.work1 を .kind[4] にまとめるべきだと思うが、 まだ Spawn_Update のdecompができていないため、レイアウトが確定していない
// ただ、スポーンテーブルで 1行で記述したいので一旦このマクロでお茶をを濁す
#define SpawnEntity(ekind, eid, ework0, ework1) ekind, .id = eid, .work0 = ework0, .work1 = ework1

#define SpawnPixelCoords(pixel_x, pixel_y) ((pixel_x) / 16), ((pixel_y) / 16)

/*
  マップ上のEntityの設計図
  ただし、どこに生成するかという座標の情報は別(同じEntityをいろんな座標に生成したいというモチベがあるため)
*/
typedef struct SpawnTemplate {
  u8 flag;        // 0x00, SpawnedEntity.flag にコピーされる制御フラグ
  u8 kind;        // 0x01, Entity.kind, u8 kind[4]; にしたい
  u8 id;          // 0x02
  u8 work0;       // 0x03, Entity.work[0]
  u8 work1;       // 0x04, Entity.work[1]
  u8 attr;        // 0x05, SA_*, bit2..7 は不使用
  u8 mettaurID;   // 0x06, メットールに置き換える際に、どのタイプのメットールにするかを表すID (0 なら置き換え対象ではない)
  u8 virusID;     // 0x07, MMBN4のウィルスに置き換える対象かを示す (0 なら置き換え対象ではない)
} SpawnTemplate;  // 8 bytes
static_assert(sizeof(SpawnTemplate) == 8);

/*
  SpawnTemplate をどこに生成するかを表す
  SpawnPoint を 配列にする際は、X座標で昇順(小->大)に並ぶ
*/
typedef struct SpawnPoint {
  s32 x;       // 0x0, .x * PIXEL(16) が実際の座標になる
  s16 y;       // 0x4, .y * PIXEL(16) が実際の座標になる
  u16 idx;     // 0x6, SpawnManager.template のインデックス, この SpawnPoint からスポーンする Entity を指定する
} SpawnPoint;  // 8 bytes
static_assert(sizeof(SpawnPoint) == 8);

// PreloadEntity.mettaurLoad / virusLoad
#define PRELOAD_NORMAL (1 << 0)    // 置き換えていないときに読み込む
#define PRELOAD_REPLACED (1 << 1)  // 置き換えているときに読み込む

// Entityのグラフィックデータ (現在のエリアに対応する .areas のビットが立っているときだけロードする)
typedef struct PreloadEntity {
  SpriteID id;       // 0x00, gCharaAnimationsTable または gObjectAnimationsTable の idx (Chara: 0..162, Object: 0..252)
  u8 areas;          // 0x01, どのエリアで有効かを示すbitfield
  u16 tileBase;      // 0x02, タイルデータの読み込み先
  u8 palID;          // 0x04, パレットの読み込み先
  u8 mettaurLoad;    // 0x05, PRELOAD_*, 雑魚敵のメットール化の有無ごとに読み込むか
  u8 virusLoad;      // 0x06, PRELOAD_*, 雑魚敵の MMBN4 のウィルスへの置き換えの有無ごとに読み込むか
  bool8 cyberColor;  // 0x07, サイバー空間にいるときに、緑色にするパレットエフェクト(PostProcess_CyberSpaceColorFilter)の対象かを表すフラグ
} PreloadEntity;     // 8 bytes
static_assert(sizeof(PreloadEntity) == 8);

// Entity + スポーン情報
typedef struct SpawnedEntity {
  struct SpawnedEntity* next;  // 0x00, リンクリストの次の要素(先頭は SpawnManager.list)
  Entity* e;                   // 0x04
  s16 sid;                     // 0x08, この SpawnedEntity が どの SpawnPoint からスポーンしたかを表す (SpawnManager.points の index)
  s16 flag;                    // 0x0A, SF_*
} SpawnedEntity;               // 12 bytes
static_assert(sizeof(SpawnedEntity) == 12);

// ステージ上のEntityのスポーンを管理する構造体
typedef struct SpawnManager {
  u32 spawnable[32 + 1];     // 0x0, 1024個のbitfield (bitが1なら、対応するEntityをスポーンできる。 すでに生成している雑魚敵 や 一度きりのアイテム の再生成を防止するために存在)
  SpawnedEntity buffer[32];  // 32個の SpawnedEntity のバッファ (つまり SpawnManager によってスポーンできる Entity は最大32体)
  SpawnedEntity* list;       // リンクリストの先頭
  SpawnedEntity* free;
  bool16 isMissionDone;  // 0x20C, 今いるステージのミッションがすでに終わっている(= フリーラン)
  u16 spawnDisabled;     // 0x20E, bit0 が 1なら、 新たに Entity をスポーンさせない (範囲外に出たEntityを消す処理は通常通り行う)
  u8 stageID;            // 0x210
  u8 area;               // 0x211, Stage area
  u16 remaining;
  const SpawnTemplate* template;  // 0x08347954 のテーブルのエントリのどれかが入る
  const SpawnPoint* points;       // sStageSpawnPointTable のテーブルのエントリのどれかが入る
  Range boundsY;                  // 0x21C, min が上端, max が下端, ここで指定されたY座標の範囲外にいる Entity は カメラの位置に関係なくスポーンしなくなる
  u16 start;                      // SpawnPoint のエントリで画面左端より左側(つまり左過ぎて画面外にあるもの)の個数, Spawn_Update ではインデックスがstart以降、つまり画面左端より右側に存在する SpawnPoint に対して Entity生成処理を行なっていく
  bool8 enemiesDeleted;           // 0x226, 雑魚敵を消去する系のサイバーエルフ発動中
  bool8 mettaursEnabled;          // 0x227: 敵がメットールに置き換えられているかを表すフラグ
  bool8 inCyberSpace;             // 0x228: サイバー空間からの出入りを検知するためのフラグ, 雑魚敵をMMBN4のウィルスにする or 元に戻す処理のトリガーとして使われる
  bool8 mmbn4EnemiesEnabled;      // 0x229: 敵がMMBN4の雑魚敵に置き換えられているかを表すフラグ
  u16 cyberOBPs;                  // 0x22A, (スプライトの)パレットID のビットフィールドで、サイバー空間のパレットエフェクトの対象を示す?
} SpawnManager;                   // 556 bytes
static_assert(sizeof(SpawnManager) == 556);

// --------------------------------------------

extern SpawnManager gSpawnManager;  // 0x0202FB90

// ステージごとのスポーンの表 (src/stage/*/spawn.c)
extern const SpawnTemplate gStage0SpawnEntity[];
extern const SpawnTemplate gSpacecraftEntity[26];
extern const SpawnTemplate gVolcanoEntity[51];
extern const SpawnTemplate gOceanEntity[31];
extern const SpawnTemplate gRepairFactoryEntity[38];
extern const SpawnTemplate gOldResidentialEntity[37];
extern const SpawnTemplate gMissileFactoryEntity[35];
extern const SpawnTemplate gTwilightDesertEntity[31];
extern const SpawnTemplate gAnatreForestEntity[34];
extern const SpawnTemplate gIceBaseEntity[38];
extern const SpawnTemplate gAreaX2Entity[36];
extern const SpawnTemplate gEnergyFacilityEntity[51];
extern const SpawnTemplate gSnowyPlainsEntity[27];
extern const SpawnTemplate gSunkenLibraryEntity[37];
extern const SpawnTemplate gGiantElevatorEntity[41];
extern const SpawnTemplate gSubArcadiaEntity[36];
extern const SpawnTemplate gWeilLaboEntity[50];
extern const SpawnTemplate gResistanceBaseEntity[64];

extern const SpawnPoint gStage0EntityCoord[2];
extern const SpawnPoint gSpacecraftSpawnPoints[68];
extern const SpawnPoint gVolcanoSpawnPoints[69];
extern const SpawnPoint gOceanEntityCoord[86];
extern const SpawnPoint gRepairFactoryEntityCoord[73];
extern const SpawnPoint gOldResidentialEntityCoord[159];
extern const SpawnPoint gMissileFactoryEntityCoord[82];
extern const SpawnPoint gTwilightDesertEntityCoord[59];
extern const SpawnPoint gAnatreForestEntityCoord[56];
extern const SpawnPoint gIceBaseEntityCoord[107];
extern const SpawnPoint gAreaX2EntityCoord[88];
extern const SpawnPoint gEnergyFacilityEntityCoord[118];
extern const SpawnPoint gSnowyPlainsEntityCoord[78];
extern const SpawnPoint gSunkenLibraryEntityCoord[99];
extern const SpawnPoint gGiantElevatorEntityCoord[65];
extern const SpawnPoint gSubArcadiaEntityCoord[62];
extern const SpawnPoint gWeilLaboEntityCoord[68];
extern const SpawnPoint gResistanceBaseEntityCoord[241];

extern const PreloadEntity sStage0ObjectPreloadTemplate[1];
extern const PreloadEntity gSpacecraftObjectPreloads[8];
extern const PreloadEntity gVolcanoObjectPreloads[20];
extern const PreloadEntity gOceanObjectPreloads[17];
extern const PreloadEntity gRepairFactoryObjectPreloads[13];
extern const PreloadEntity gOldResidentialObjectPreloads[15];
extern const PreloadEntity gMissileFactoryObjectPreloads[14];
extern const PreloadEntity gTwilightDesertObjectPreloads[13];
extern const PreloadEntity gAnatreForestObjectPreloads[16];
extern const PreloadEntity gIceBaseObjectPreloads[18];
extern const PreloadEntity gAreaX2ObjectPreloads[13];
extern const PreloadEntity gEnergyFacilityObjectPreloads[16];
extern const PreloadEntity gSnowyPlainsObjectPreloads[13];
extern const PreloadEntity gSunkenLibraryObjectPreloads[12];
extern const PreloadEntity gGiantElevatorObjectPreloads[19];
extern const PreloadEntity gSubArcadiaObjectPreloads[14];
extern const PreloadEntity gWeilLaboObjectPreloads[13];
extern const PreloadEntity gResistanceBaseObjectPreloads[41];

// --------------------------------------------

void Spawn_Init(u8 stageID, bool8 missionDone);
Entity* Spawn_CreateEntity(u8 kind, u8 id);
void Spawn_DeleteEntity(Entity* e);
void Spawn_ClipRange(s32 top, s32 bottom);

void Spawn_Update(Coords32* cameraPos);

#endif  // __INCLUDE_SPAWN_H__
