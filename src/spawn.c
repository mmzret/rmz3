#include "spawn.h"

#include "boss.h"
#include "cyberelf.h"
#include "enemy.h"
#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "palette.h"
#include "pickup.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "solid.h"
#include "vfx.h"

// Entity のスポーン管理
// Entity の生成は
//   1. 手動で作成 (例: プレイヤーがダッシュした際には CreateAfterImages が呼ばれて残像が生成される)
//   2. ゲームスクリプト の spawn コマンド (ハンドラ: ScriptCmd_Spawn) で生成
//   3. カメラの位置 (≒ プレイヤーの座標) が SpawnPoint に 入ったら 自動で生成 (逆に離れたら消す)
// の3通りある
// SpawnManager は このうち 3. の管理をしている

SpawnManager gSpawnManager;  // 0x0202FB90

static void Spawn_ReleaseAll(void);
static SpawnedEntity* Spawn_Alloc(void);
static void Spawn_Release(SpawnedEntity*);
static void Spawn_LoadAreaGraphics(u8 stageID, u8 area);
static void Spawn_LoadMettaurGraphics(u8 stageID, u8 area);
static void Spawn_LoadVirusGraphics(u8 stageID, u8 area);
static void Spawn_RemoveEnemyChildren(void);
static void Spawn_RemoveVirusEntities(void);

extern const AreaChecker gAreaCheckers[STAGE_COUNT];

static const SpawnTemplate* const sStageEntityTemplate[STAGE_COUNT] = {
    [ST_NONE] = (void*)gStage0SpawnEntity,
    [ST_SPACECRAFT] = (void*)gSpacecraftEntity,
    [ST_VOLCANO] = (void*)gVolcanoEntity,
    [ST_OCEAN] = (void*)gOceanEntity,
    [ST_REPAIR_FACTORY] = (void*)gRepairFactoryEntity,
    [ST_OLD_RESIDENTIAL] = (void*)gOldResidentialEntity,
    [ST_MISSILE_FACTORY] = (void*)gMissileFactoryEntity,
    [ST_TWILIGHT_DESERT] = (void*)gTwilightDesertEntity,
    [ST_ANATRE_FOREST] = (void*)gAnatreForestEntity,
    [ST_ICE_BASE] = (void*)gIceBaseEntity,
    [ST_AREA_X2] = (void*)gAreaX2Entity,
    [ST_E_FACILITY] = (void*)gEnergyFacilityEntity,
    [ST_SNOWY_PLAINS] = (void*)gSnowyPlainsEntity,
    [ST_SUNKEN_LIBRARY] = (void*)gSunkenLibraryEntity,
    [ST_GIANT_ELEVATOR] = (void*)gGiantElevatorEntity,
    [ST_SUB_ARCADIA] = (void*)gSubArcadiaEntity,
    [ST_WEILS_LABO] = (void*)gWeilLaboEntity,
    [ST_BASE] = (void*)gResistanceBaseEntity,
};  // 0x08347954

static const SpawnPoint* const sStageSpawnPointTable[STAGE_COUNT] = {
    [ST_NONE] = gStage0EntityCoord,
    [ST_SPACECRAFT] = gSpacecraftSpawnPoints,
    [ST_VOLCANO] = gVolcanoSpawnPoints,
    [ST_OCEAN] = gOceanEntityCoord,
    [ST_REPAIR_FACTORY] = gRepairFactoryEntityCoord,
    [ST_OLD_RESIDENTIAL] = gOldResidentialEntityCoord,
    [ST_MISSILE_FACTORY] = gMissileFactoryEntityCoord,
    [ST_TWILIGHT_DESERT] = gTwilightDesertEntityCoord,
    [ST_ANATRE_FOREST] = gAnatreForestEntityCoord,
    [ST_ICE_BASE] = gIceBaseEntityCoord,
    [ST_AREA_X2] = gAreaX2EntityCoord,
    [ST_E_FACILITY] = gEnergyFacilityEntityCoord,
    [ST_SNOWY_PLAINS] = gSnowyPlainsEntityCoord,
    [ST_SUNKEN_LIBRARY] = gSunkenLibraryEntityCoord,
    [ST_GIANT_ELEVATOR] = gGiantElevatorEntityCoord,
    [ST_SUB_ARCADIA] = gSubArcadiaEntityCoord,
    [ST_WEILS_LABO] = gWeilLaboEntityCoord,
    [ST_BASE] = gResistanceBaseEntityCoord,
};  // 0x0834799C

static const PreloadEntity* const sStagePreloadEntities[STAGE_COUNT] = {
    [ST_NONE] = sStage0ObjectPreloadTemplate,
    [ST_SPACECRAFT] = gSpacecraftObjectPreloads,
    [ST_VOLCANO] = gVolcanoObjectPreloads,
    [ST_OCEAN] = gOceanObjectPreloads,
    [ST_REPAIR_FACTORY] = gRepairFactoryObjectPreloads,
    [ST_OLD_RESIDENTIAL] = gOldResidentialObjectPreloads,
    [ST_MISSILE_FACTORY] = gMissileFactoryObjectPreloads,
    [ST_TWILIGHT_DESERT] = gTwilightDesertObjectPreloads,
    [ST_ANATRE_FOREST] = gAnatreForestObjectPreloads,
    [ST_ICE_BASE] = gIceBaseObjectPreloads,
    [ST_AREA_X2] = gAreaX2ObjectPreloads,
    [ST_E_FACILITY] = gEnergyFacilityObjectPreloads,
    [ST_SNOWY_PLAINS] = gSnowyPlainsObjectPreloads,
    [ST_SUNKEN_LIBRARY] = gSunkenLibraryObjectPreloads,
    [ST_GIANT_ELEVATOR] = gGiantElevatorObjectPreloads,
    [ST_SUB_ARCADIA] = gSubArcadiaObjectPreloads,
    [ST_WEILS_LABO] = gWeilLaboObjectPreloads,
    [ST_BASE] = gResistanceBaseObjectPreloads,
};  // 0x083479E4

void Spawn_Init(u8 stageID, bool8 missionDone) {
  s32 i;
  gSpawnManager.isMissionDone = missionDone;
  gSpawnManager.spawnDisabled = 0;
  gSpawnManager.stageID = stageID;
  gSpawnManager.start = 1;
  gSpawnManager.boundsY.min = -0x7FFFFFFF;
  gSpawnManager.boundsY.max = 0x7FFFFFFF;
  gSpawnManager.area = 0xFF;
  gSpawnManager.enemiesDeleted = FALSE, gSpawnManager.mettaursEnabled = FALSE, gSpawnManager.inCyberSpace = FALSE;
  gSpawnManager.cyberOBPs = 0;
  gSpawnManager.mmbn4EnemiesEnabled = FALSE;
  Spawn_ReleaseAll();
  for (i = 0; i < 33; i++) gSpawnManager.spawnable[i] = -1;
  gSpawnManager.template = sStageEntityTemplate[stageID];
  gSpawnManager.points = sStageSpawnPointTable[stageID];
}

// 毎フレーム, カメラのまわりの SpawnPoint から Entity をスポーンさせ, 離れた Entity を片付ける
// サイバー空間, キーナイト系のサイバーエルフ, メットール化による雑魚敵の置き換えや消去もここで行う
// 残差はほぼレジスタ割当 (826 対 828 命令), ほかに MMBN4 から戻すループの回転と, スポーンのループの sp->idx の読み直しが合わない
// 生の座標を tx/ty に入れ直して使い回すと差分が 92 -> 65 hunk に減る (原典は変数を使い回していた可能性), ブロックごとに変数を宣言すると大きく縮む
// スポーンの 3 分岐をマクロで丸ごと展開すると末尾が cross-jump でまとまらず 878 命令に増える (原典は末尾が 1 か所), REPLACE と IN_SPAWN_ROWS は出力に影響しない
// Tier A-C は試済 (宣言順, ループの書き方と比較の向き, const の有無, マクロ)
NON_MATCH void Spawn_Update(Coords32* cameraPos) {
#ifdef NONMATCHING_C
  u8 stageID = gSpawnManager.stageID;
  u8 area = gAreaCheckers[stageID](cameraPos);  // カメラがステージのどのエリアにいるか
  const SpawnTemplate* templates = gSpawnManager.template;
  const SpawnPoint* points = gSpawnManager.points;
  s32 tx, ty;
  s32 idx;

// SpawnPoint の行 row が, カメラの位置の行 center から上下 10 タイル以内か
#define IN_SPAWN_ROWS(row, center) (((row) - (center) >= -10) && ((row) - (center) < 10))

// cur の Entity を消して, 同じ位置に kind, id の Entity を作り直す (work[0] だけ指定する)
#define REPLACE(kind, id, work0)      \
  {                                   \
    Entity* p;                        \
    Spawn_DeleteEntity(e);            \
    p = Spawn_CreateEntity(kind, id); \
    if (p != NULL) {                  \
      p->work[0] = (work0);           \
      p->work[1] = 0;                 \
      p->pos.x = (cur->e->pos).x;     \
      p->pos.y = (cur->e->pos).y;     \
    }                                 \
    cur->e = p;                       \
  }

  if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE) && !IS_METTAUR) {
    // サイバー空間に入ったら, 置き換え対象の雑魚敵を MMBN4 のウィルスに置き換える
    if (!gSpawnManager.inCyberSpace) {
      SpawnedEntity* cur;
      gSpawnManager.inCyberSpace = TRUE;
      // エグゼ4 から受け取ったデータがあるときだけ置き換える (0x32DA はデータが無いときの値)
      gSpawnManager.mmbn4EnemiesEnabled = IS_MMBN4_DATA_SAVED();
      if (gSpawnManager.mmbn4EnemiesEnabled) Spawn_LoadVirusGraphics(stageID, area);

      cur = gSpawnManager.list;
      while (gSpawnManager.mmbn4EnemiesEnabled && cur != NULL) {
        SpawnedEntity* next = cur->next;
        Entity* e = cur->e;
        if (e != NULL && templates[points[cur->sid].idx].virusID) {
          if (e->mode[0] >= ENTITY_DIE) {
            // 倒されかけの敵は置き換えずに消す
            Spawn_DeleteEntity(e);
            cur->e = NULL;
          } else {
            REPLACE(ENTITY_ENEMY, templates[points[cur->sid].idx].virusID + (ENEMY_BEETANK - VIRUS_BEETANK), 0);
          }
        }
        cur = next;
      }
      // 置き換えた敵が作っていた子 Entity (ジャイロキャノンのプロペラなど) を消す
      if (gSpawnManager.mmbn4EnemiesEnabled) Spawn_RemoveEnemyChildren();
    }
  } else {
    // サイバー空間から出たら (またはメットール化したら), MMBN4 のウィルスを元の敵に戻す
    if (gSpawnManager.inCyberSpace) {
      SpawnedEntity* cur;
      gSpawnManager.inCyberSpace = FALSE;
      cur = gSpawnManager.list;
      while (gSpawnManager.mmbn4EnemiesEnabled && cur != NULL) {
        SpawnedEntity* next = cur->next;
        Entity* e = cur->e;
        if (e != NULL && templates[points[cur->sid].idx].virusID) {
          if (e->mode[0] >= ENTITY_DIE) {
            Spawn_DeleteEntity(e);
            cur->e = NULL;
          } else {
            Entity* p;
            Spawn_DeleteEntity(e);
            p = Spawn_CreateEntity(templates[points[cur->sid].idx].kind, templates[points[cur->sid].idx].id);
            if (p == NULL) {
              Spawn_Release(cur);
            } else {
              // メットール化で戻すときは今いる位置に, そうでなければ SpawnPoint に作り直す
              p->work[0] = templates[points[cur->sid].idx].work0;
              p->work[1] = templates[points[cur->sid].idx].work1;
              if (!IS_METTAUR) {
                p->pos.x = points[cur->sid].x * PIXEL(16) + PIXEL(8);
                p->pos.y = points[cur->sid].y * PIXEL(16) + (PIXEL(8) - 1);
              } else {
                p->pos.x = (cur->e->pos).x;
                p->pos.y = (cur->e->pos).y;
              }
              cur->e = p;
            }
          }
        }
        cur = next;
      }
      // ウィルスが撃った弾などを消して, 元の敵のグラフィックを読み込み直す
      if (gSpawnManager.mmbn4EnemiesEnabled) {
        Spawn_RemoveVirusEntities();
        gSpawnManager.mmbn4EnemiesEnabled = FALSE;
        Spawn_LoadAreaGraphics(stageID, area);
      }
    }
  }

  // キーナイト系のサイバーエルフが発動したら, 対象の雑魚敵を消す
  if (FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED) && !gSpawnManager.enemiesDeleted) {
    SpawnedEntity* cur = gSpawnManager.list;
    while (cur != NULL) {
      SpawnedEntity* next = cur->next;
      Entity* e = cur->e;
      if (e != NULL && (templates[points[cur->sid].idx].attr & SA_KNIGHT)) {
        if (cur->flag & SF_RESPAWN) SET_FLAG32(gSpawnManager.spawnable, cur->sid);  // また出てくる敵は, あとでスポーンし直せるようにしておく
        Spawn_DeleteEntity(e);
        Spawn_Release(cur);
      }
      cur = next;
    }
    gSpawnManager.enemiesDeleted = TRUE;
  }

  // メットール化したら, 置き換え対象の雑魚敵をメットールに置き換える
  if (IS_METTAUR && !gSpawnManager.mettaursEnabled) {
    SpawnedEntity* cur;
    Spawn_LoadMettaurGraphics(stageID, area);
    cur = gSpawnManager.list;
    while (cur != NULL) {
      SpawnedEntity* next = cur->next;
      Entity* e = cur->e;
      if (e != NULL && templates[points[cur->sid].idx].mettaurID) {
        if (e->mode[0] >= ENTITY_DIE) {
          Spawn_DeleteEntity(e);
          cur->e = NULL;
        } else {
          REPLACE(ENTITY_ENEMY, ENEMY_METTAUR, templates[points[cur->sid].idx].mettaurID - 1);
        }
      }
      cur = next;
    }
    gSpawnManager.mettaursEnabled = TRUE;
  }

#undef REPLACE

  // エリアが変わったら, そのエリアで使う Entity のグラフィックを読み込む
  if (gSpawnManager.area != area) Spawn_LoadAreaGraphics(stageID, area);

  // start を, 画面の左端 (12 タイル左) より右にある最初の SpawnPoint に合わせる
  // SpawnPoint は x の順に並んでいて, 1 フレームでカメラは大きく動かないので, 前の start から前後にずらして探す
  tx = TILE_POS(cameraPos->x);
  ty = TILE_POS(cameraPos->y);
  idx = gSpawnManager.start;
  while ((tx - 12) < points[idx].x) idx--;
  while ((tx - 12) >= points[idx].x) idx++;
  gSpawnManager.start = idx;

  if (!(gSpawnManager.spawnDisabled & 1)) {
    const SpawnPoint* sp;
    SpawnedEntity* cur;
    s32 x, y;

    // 画面の右端 (12 タイル右) までの SpawnPoint のうち, 上下 10 タイル以内でまだスポーンしていないものから Entity を作る
    for (sp = &points[idx]; sp->x < (tx + 12); sp++, idx++) {
      SpawnedEntity* se;
      Entity* p;
      s32 py;
      if (!IN_SPAWN_ROWS(sp->y, ty)) continue;
      if (!FLAG32(gSpawnManager.spawnable, idx)) continue;  // スポーン済みか, 一度きりですでに出した
      py = sp->y * PIXEL(16);
      if (py < gSpawnManager.boundsY.min || py > gSpawnManager.boundsY.max) continue;                    // Spawn_ClipRange で決めた縦の範囲の外
      if (gSpawnManager.enemiesDeleted && (templates[sp->idx].attr & SA_KNIGHT)) continue;               // キーナイト系で消した雑魚敵
      if (gSpawnManager.isMissionDone == TRUE && (templates[sp->idx].attr & SA_MISSION_ONLY)) continue;  // ミッションを終えたステージ (フリーラン) では, ミッション中にだけ出す Entity を出さない
      se = Spawn_Alloc();
      if (se == NULL) continue;  // SpawnedEntity が 32 個とも使われている

      // メットール化やウィルス化しているなら, 置き換え先の敵を作る
      if (gSpawnManager.mettaursEnabled && templates[sp->idx].mettaurID) {
        p = Spawn_CreateEntity(ENTITY_ENEMY, ENEMY_METTAUR);
        if (p == NULL) {
          Spawn_Release(se);
          continue;
        }
        p->work[0] = templates[sp->idx].mettaurID - 1;
        p->work[1] = 0;
      } else if (gSpawnManager.mmbn4EnemiesEnabled && templates[sp->idx].virusID) {
        p = Spawn_CreateEntity(ENTITY_ENEMY, templates[sp->idx].virusID + (ENEMY_BEETANK - VIRUS_BEETANK));
        if (p == NULL) {
          Spawn_Release(se);
          continue;
        }
        p->work[0] = 0;
        p->work[1] = 0;
      } else {
        p = Spawn_CreateEntity(templates[sp->idx].kind, templates[sp->idx].id);
        if (p == NULL) {
          Spawn_Release(se);
          continue;
        }
        p->work[0] = templates[sp->idx].work0;
        p->work[1] = templates[sp->idx].work1;
      }
      // タイルの真ん中に置く
      p->pos.x = sp->x * PIXEL(16) + PIXEL(8);
      p->pos.y = sp->y * PIXEL(16) + (PIXEL(8) - 1);
      se->e = p;
      se->sid = idx;
      se->flag = templates[sp->idx].flag;
      CLEAR_FLAG32(gSpawnManager.spawnable, idx);  // 片付けるまで同じ SpawnPoint から二重にスポーンさせない
    }

    // スポーンさせた Entity のうち, 消えたものや カメラから離れたものを片付ける
    x = cameraPos->x;
    y = cameraPos->y;
    cur = gSpawnManager.list;
    while (cur != NULL) {
      SpawnedEntity* next = cur->next;
      Entity* e = cur->e;
      if (e == NULL || (cur->flag & SF_ZOMBIE)) {
        // Entity が無いか消えかけで, SpawnPoint もスポーンする範囲から外れたら, SpawnedEntity を返す
        // 範囲の中にある間は返さないので, 倒した敵が画面内ですぐにまた出てくることはない
        if (e != NULL && e->mode[0] > ENTITY_DIE) cur->e = NULL;  // 消え切った
        if (!(cur->sid >= gSpawnManager.start && cur->sid < idx && IN_SPAWN_ROWS(points[cur->sid].y, TILE_POS(y)))) {
          if (cur->flag & SF_RESPAWN) SET_FLAG32(gSpawnManager.spawnable, cur->sid);
          Spawn_Release(cur);
        }
      } else if (e->mode[0] > ENTITY_DIE) {
        // 消えた, カリングしない Entity は, SpawnPoint が範囲から外れたあとにまたスポーンできるようにする
        if (cur->flag & SF_NO_CULLING) cur->flag |= SF_RESPAWN;
        cur->flag |= SF_ZOMBIE;
        cur->e = NULL;
      } else if (e->mode[0] > ENTITY_UPDATE) {
        // 倒された, 消え切るまで Entity は残す
        if (cur->flag & SF_NO_CULLING) cur->flag |= SF_RESPAWN;
        cur->flag |= SF_ZOMBIE;
      } else if (!(cur->flag & (SF_FLAG_3 | SF_NO_CULLING))) {
        // カメラから左右 208px か上下 192px 以上離れて, SpawnPoint もスポーンする範囲から外れたら消す
        // SF_RESPAWN を立てるので, 範囲に戻ってきたらまたスポーンする
        if (!((e->pos.x - x >= -PIXEL(208)) && (e->pos.x - x < PIXEL(208))) || !((e->pos.y - y >= -PIXEL(192)) && (e->pos.y - y < PIXEL(192)))) {
          if (!(cur->sid >= gSpawnManager.start && cur->sid < idx && IN_SPAWN_ROWS(points[cur->sid].y, TILE_POS(y)))) {
            Spawn_DeleteEntity(e);
            cur->flag |= SF_ZOMBIE | SF_RESPAWN;
            cur->e = NULL;
          }
        }
      }
      cur = next;
    }
  }
#undef IN_SPAWN_ROWS
#else
  INCFUNC("asm/func/Spawn_Update.inc");
#endif
}

// Create SpawnedEntity or ScriptActor
Entity* Spawn_CreateEntity(u8 kind, u8 id) {
  Entity* p;

  switch (kind) {
    case ENTITY_PLAYER: {
      p = Player_Alloc();
      if (p != NULL) {
        p->renderPrio = 16;
        INIT_PLAYER_ROUTINE((Player*)p, id);
      }
      break;
    }
    case ENTITY_BOSS: {
      p = AllocEntityLast(gBossHeaderPtr);
      if (p != NULL) {
        INIT_BOSS_ROUTINE((Boss*)p, id);
      }
      break;
    }
    case ENTITY_ENEMY: {
      p = AllocEntityLast(gEnemyHeaderPtr);
      if (p != NULL) {
        INIT_ENEMY_ROUTINE(p, id);
      }
      break;
    }
    case ENTITY_PROJECTILE: {
      p = AllocEntityLast(gProjectileHeaderPtr);
      if (p != NULL) {
        INIT_PROJECTILE_ROUTINE(p, id);
      }
      break;
    }
    case ENTITY_VFX: {
      p = AllocEntityLast(gVFXHeaderPtr);
      if (p != NULL) {
        INIT_VFX_ROUTINE(p, id);
      }
      break;
    }
    case ENTITY_SOLID: {
      p = AllocEntityFirst(gSolidHeaderPtr);
      if (p != NULL) {
        INIT_SOLID_ROUTINE(p, id);
      }
      break;
    }
    case ENTITY_ITEM: {
      p = AllocEntityLast(gPickupHeaderPtr);
      if (p != NULL) {
        INIT_ITEM_ROUTINE(p, id);
      }
      break;
    }
    case ENTITY_ELF: {
      p = AllocEntityLast(gElfHeaderPtr);
      if (p != NULL) {
        INIT_ELF_ROUTINE(p, id);
      }
      break;
    }
    case ENTITY_WEAPON:
    default: {
      p = NULL;
      break;
    }
  }

  return p;
}

void Spawn_DeleteEntity(Entity* p) {
  switch (p->kind) {
    case ENTITY_PLAYER: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_PLAYER_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_WEAPON: {
      break;
    }
    case ENTITY_BOSS: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_ENEMY: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_PROJECTILE: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_VFX: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_SOLID: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_ITEM: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ITEM_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
    case ENTITY_ELF: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ELF_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
  }
}

// 0x080186C8
// SpawnManager のY方向の有効範囲を設定する。 範囲外 (y < top || y > bottom) のEntity は (カメラの位置に関係なく) スポーンさせない & 既にスポーンしているEntityは削除する
void Spawn_ClipRange(s32 top, s32 bottom) {
  SpawnedEntity* p;
  const SpawnPoint* c;
  gSpawnManager.boundsY.min = top;
  gSpawnManager.boundsY.max = bottom;
  c = gSpawnManager.points;

  p = gSpawnManager.list;
  while (p != NULL) {
    SpawnedEntity* next = p->next;
    Entity* e = p->e;

    if (e != NULL && !(p->flag & SF_ZOMBIE)) {
      const s32 y = c[p->sid].y * PIXEL(16);
      if (y < gSpawnManager.boundsY.min || y > gSpawnManager.boundsY.max) {
        if (p->flag & (SF_NO_CULLING | SF_RESPAWN)) {
          SET_FLAG32(gSpawnManager.spawnable, p->sid);
        }
        Spawn_DeleteEntity((void*)e);
        Spawn_Release(p);
      }
    }

    p = next;
  }
}

static void Spawn_ReleaseAll(void) {
  s32 i;
  gSpawnManager.free = NULL;
  for (i = 0; i < 32; i++) {
    gSpawnManager.buffer[i].next = gSpawnManager.free;
    gSpawnManager.free = &gSpawnManager.buffer[i];
  }
  gSpawnManager.list = NULL;
  gSpawnManager.remaining = 32;
}

// SpawnManager.buffer から SpawnedEntity を1つ割り当てる。 (この関数では 対応する Entity は生成されない点に注意)
static SpawnedEntity* Spawn_Alloc(void) {
  SpawnedEntity* newObj;
  SpawnedEntity** next;
  if (gSpawnManager.remaining == 0) {
    return NULL;
  }
  gSpawnManager.remaining--;
  newObj = gSpawnManager.free;
  next = &newObj->next;
  gSpawnManager.free = (gSpawnManager.free)->next;
  *next = gSpawnManager.list;
  gSpawnManager.list = newObj;
  return newObj;
}

static void Spawn_Release(SpawnedEntity* p) {
  SpawnedEntity* p1 = gSpawnManager.list;
  SpawnedEntity* p2 = gSpawnManager.list;
  while (p1 != p) {
    p2 = p1;
    p1 = p2->next;
  }

  if (p1 == p2) {
    gSpawnManager.list = p->next;
  } else {
    p2->next = p->next;
  }

  p->next = gSpawnManager.free;
  gSpawnManager.free = p;
  gSpawnManager.remaining++;
}

// MMBN4のウィルスを元の敵に置き換えるとき or ステージエリアが変わったとき に呼ばれる
NON_MATCH static void Spawn_LoadAreaGraphics(u8 stageID, u8 area) {
#ifdef NONMATCHING_C
  SpawnManager* sman;

  const PreloadEntity* preload = sStagePreloadEntities[stageID];
  if (gSpawnManager.area == 0xFF) {
    LOAD_OBJECT_GRAPHIC(OM000_COMMON_FX);
    LOAD_OBJECT_GRAPHIC(OM002_LEMON);
    LOAD_OBJECT_GRAPHIC(OM003_EMOTION_BUBBLE);
    LOAD_OBJECT_GRAPHIC(OM209_NUMBER);
    LOAD_OBJECT_GRAPHIC(OM167_LIFE_ENERGY + gSystemSaveData.lifeEnergy);
    LOAD_OBJECT_GRAPHIC(OM170_ECRYSTAL + gSystemSaveData.crystal);
    LOAD_OBJECT_GRAPHIC(OM173_EXLIFE + gSystemSaveData.zPanel);
    LOAD_OBJECT_GRAPHIC(OM176_RESULT_DISK + gSystemSaveData.disk);
    MemFill32(0xFFFFFFFF, (void*)&gPaletteManager.buf[(16 + 13) * 16], 32);  // fill OBP13 with white
    gSpawnManager.area = 0xFE;
  }
  sman = &gSpawnManager;
  if (!(sman->spawnDisabled & 1)) {
    if (gSpawnManager.area == 0xFE) {
      while (preload->id != 0xFF) {
        gObjectTilenums[preload->id] = preload->tileBase;
        gObjectPalIDs[preload->id] = preload->palID;
        preload = &preload[1];
      }
    }
    sman->cyberOBPs = 0;
    preload = sStagePreloadEntities[stageID];  // 先頭を指し直す
    while (preload->id != 0xFF) {
      if (preload->areas & (1 << area)) {
        u32 val, mask;
        if (sman->mettaursEnabled) {
          val = preload->mettaurLoad, mask = PRELOAD_REPLACED;
        } else {
          val = preload->mettaurLoad, mask = PRELOAD_NORMAL;
        }
        if (val & mask) {
          if (sman->mmbn4EnemiesEnabled) {
            val = preload->virusLoad, mask = PRELOAD_REPLACED;
          } else {
            val = preload->virusLoad, mask = PRELOAD_NORMAL;
          }
          if (val & mask) {
            if (preload->cyberColor) {
              sman->cyberOBPs |= (1 << preload->palID);
            } else {
              sman->cyberOBPs &= ~(1 << preload->palID);
            }
            gObjectTilenums[preload->id] = preload->tileBase;
            gObjectPalIDs[preload->id] = preload->palID;
            LOAD_OBJECT_GRAPHIC(preload->id);
          }
        }
      }
      preload = &preload[1];
    }
    sman->area = area;
  }
#else
  INCFUNC("asm/func/Spawn_LoadAreaGraphics.inc");
#endif
}

// メットール化 を実行する直前に呼ばれる
static void Spawn_LoadMettaurGraphics(u8 stageID, u8 area) {
  const PreloadEntity* preload;

  for (preload = sStagePreloadEntities[stageID]; preload->id != 0xFF; preload++) {
    if (((preload->areas >> area) & 1) && (preload->mettaurLoad & PRELOAD_REPLACED)) {
      if (gSpawnManager.mmbn4EnemiesEnabled) {
        if (!(preload->virusLoad & PRELOAD_REPLACED)) continue;
      } else {
        if (!(preload->virusLoad & PRELOAD_NORMAL)) continue;
      }
      if (preload->cyberColor) {
        gSpawnManager.cyberOBPs |= (1 << preload->palID);
      } else {
        gSpawnManager.cyberOBPs &= ~(1 << preload->palID);
      }
      gObjectTilenums[preload->id] = preload->tileBase;
      gObjectPalIDs[preload->id] = preload->palID;
      LOAD_OBJECT_GRAPHIC(preload->id);
    }
  }
}

// 雑魚敵を MMBN4 のウィルスに置き換える直前に, 今のエリアで使うウィルスのグラフィックを読み込む
static void Spawn_LoadVirusGraphics(u8 stageID, u8 area) {
  const PreloadEntity* preload;

  for (preload = sStagePreloadEntities[stageID]; preload->id != 0xFF; preload++) {
    if (preload->areas & (1 << area)) {
      if (gSpawnManager.mettaursEnabled) {
        if (!(preload->mettaurLoad & PRELOAD_REPLACED)) continue;
      } else {
        if (!(preload->mettaurLoad & PRELOAD_NORMAL)) continue;
      }
      if (preload->virusLoad & PRELOAD_REPLACED) {
        if (preload->cyberColor) {
          gSpawnManager.cyberOBPs |= (1 << preload->palID);
        } else {
          gSpawnManager.cyberOBPs &= ~(1 << preload->palID);
        }
        gObjectTilenums[preload->id] = preload->tileBase;
        gObjectPalIDs[preload->id] = preload->palID;
        LOAD_OBJECT_GRAPHIC(preload->id);
      }
    }
  }
}

// 敵 を MMBN4のウィルスに置き換える前に、元の敵が生成した 子Entity (例: ジャイロキャノンのプロペラ) などを削除する
// 0x08018E20
static void Spawn_RemoveEnemyChildren(void) {
  Entity* p;
  {
    EntityHeader* h = gVFXHeaderPtr;
    p = GetEntityList(h);

    while (p != ((void*)&h->tail)) {
      if ((p->mode[0] < ENTITY_DISAPPEAR) && (p->id == VFX_P_AQUA)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p = GetNextEntity(h);
    }
  }

  {
    EntityHeader* h = gProjectileHeaderPtr;
    p = GetEntityList(h);

    while (p != ((void*)&h->tail)) {
      if ((p->mode[0] < ENTITY_DISAPPEAR) && (p->id == PROJ_SHOTCOUNTER_BULLET || p->id == PROJ_2 || p->id == PROJ_3 || p->id == PROJ_6 || p->id == PROJ_8)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p = GetNextEntity(h);
    }
  }

  {
    EntityHeader* h = gEnemyHeaderPtr;
    p = GetEntityList(h);

    // 敵によっては1体で複数のEntityを生成する場合があるので、それらを削除
    // 例: ジャイロキャノン は 本体+プロペラ で 2Entity (置き換えるのは本体なので、プロペラは削除)
    while (p != ((void*)&h->tail)) {
      if (p->mode[0] < ENTITY_DISAPPEAR) {
        u32 id;
        if (
            // clang-format off
          (id = p->id, ((id == ENEMY_GYRO_CANNON) || (id == ENEMY_PURPLE_NERPLE)) && ((p->work[0] == 1) || ((id == ENEMY_PURPLE_NERPLE) && (p->work[0] == 2))))
            ||
          ((p->id == ENEMY_GENERATOR_CANNON) && (p->work[0] == 1))
            ||
          (p->id == ENEMY_HEAVY_CANNON_BALL)
            // clang-format on
        ) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      p = GetNextEntity(h);
    }
  }
}

// 0x08018FA0
static void Spawn_RemoveVirusEntities(void) {
  Entity* p;
  {
    EntityHeader* h = gVFXHeaderPtr;
    p = GetEntityList(h);

    while (p != ((void*)&h->tail)) {
      if ((p->mode[0] < ENTITY_DISAPPEAR) && (p->id == VFX_VIRUS_DELETION)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p = GetNextEntity(h);
    }
  }

  {
    EntityHeader* h = gProjectileHeaderPtr;
    p = GetEntityList(h);

    while (p != ((void*)&h->tail)) {
      if ((p->mode[0] < ENTITY_DISAPPEAR) && (p->id == PROJ_16 || p->id == PROJ_17)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p = GetNextEntity(h);
    }
  }

  {
    EntityHeader* h = gEnemyHeaderPtr;
    p = GetEntityList(h);

    while (p != ((void*)&h->tail)) {
      if ((p->mode[0] < ENTITY_DISAPPEAR) && (p->id == ENEMY_BEETANK || p->id == ENEMY_SWORDY || p->id == ENEMY_PUFFY)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p = GetNextEntity(h);
    }
  }
}
