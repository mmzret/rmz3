#include "enemy.h"
#include "entity_system.h"
#include "global.h"
#include "pickup.h"
#include "progress.h"
#include "solid_id.h"
#include "stagerun.h"
#include "world.h"

// Disk drop from enemy
typedef struct DiskDrop {
  s16 stageID;
  s16 mapID;         // gWorld.map.id & 0x7F (読み込まれているマップ) と比べる, データではすべて stageID と同じ値
  s16 killCountIdx;  // gRunProgress.progress.vars の添字, 敵の種類ごとの撃破数 (PVAR_KILL_COUNT から) のどれを数えるか
  s16 type;          // entity type (e.g. Solid, Enemy, ...)
  s16 id;            // entity id (e.g. Enemy.id)
  s16 kind;          // Enemy.work[0] (セーメランの場合は本体だけカウントするみたいな用途で使う)
  s16 count;         // シークレットディスクを落とすのに必要な撃破数
  DiskNOs16 diskNo;  // ディスク番号
} DiskDrop;          // 16 bytes

static const s8 sMiddleBossDiskNo[8];
static const u16 sItemDropRates[ITEM_COUNT][7];
static const ALIGNED(2) DiskDrop sEnemyDiskDrops[42];
static const u8 sStageEnemyDiskDrops[STAGE_COUNT];

u32 TryDropItem(u32 table, Coords32* c) {
  u16 n;
  u8 rng = RANDOM(gRng);

  if (table >= ITEM_COUNT) {  // Secret Disk
    n = table - 9;
    if (IS_DISK_UNLOCKED(gStageDiskManager.disk, sMiddleBossDiskNo[n] - 1)) {
      return FALSE;
    }
    CreateMapDisk(sMiddleBossDiskNo[n], c, 1);
    return TRUE;
  }

  if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) table = 8;
  if (FLAG(gRunProgress.progress.flags, DYLPHINA_ENABLED)) table = 5;

  for (n = 0; n < 6; n++) {
    if (rng < sItemDropRates[table][n]) {
      break;
    }
  }
  if (n != 0) {
    CreatePickupItem(n - 1, c, 0);
  }
  return n;
}

// 残差は i++ の u8 マスク (lsls/lsrs) とレジスタの番号, 目標は i を 32 ビットのまま増やすが i * 16 を強さの軽減で消さない (u32 にすると消える)
// Tier A-B は試済 (表をポインタ変数や const を外した型で読む, while (TRUE) の先頭で判定, 1 件分のポインタ, stage と i の型), 未: Tier C, permuter は toml が無く動かない
NON_MATCH void TryDropEnemyDisk(Entity* p, Coords32* c) {
#ifdef NONMATCHING_C
  u16 stage = gStageRun.id;
  u8 i = sStageEnemyDiskDrops[stage];
  if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) return;

  for (; sEnemyDiskDrops[i].stageID == stage; i++) {
    if ((gWorld.map.id & 0x7F) != sEnemyDiskDrops[i].mapID) continue;
    if (p->id != sEnemyDiskDrops[i].id) continue;
    if (p->kind != sEnemyDiskDrops[i].type) continue;
    if ((sEnemyDiskDrops[i].kind != -1) && (p->work[0] != sEnemyDiskDrops[i].kind)) continue;

    if (gRunProgress.progress.vars[sEnemyDiskDrops[i].killCountIdx] < 255) gRunProgress.progress.vars[sEnemyDiskDrops[i].killCountIdx]++;
    if (gRunProgress.progress.vars[sEnemyDiskDrops[i].killCountIdx] == sEnemyDiskDrops[i].count) {
      u8* disks = gStageDiskManager.disk;
      s32 diskID = sEnemyDiskDrops[i].diskNo - 1;
      if (IS_DISK_UNLOCKED(disks, diskID)) return;
      if (countSpecificEntities2(gPickupHeaderPtr, 1, sEnemyDiskDrops[i].diskNo, 0) == 0) {
        if (CreateMapDisk(sEnemyDiskDrops[i].diskNo, c, 0) == NULL) {
          gRunProgress.progress.vars[sEnemyDiskDrops[i].killCountIdx]--;
          return;
        }
      }
      gRunProgress.progress.vars[sEnemyDiskDrops[i].killCountIdx] = 0;
    }
    return;
  }
#else
  INCFUNC("asm/func/TryDropEnemyDisk.inc");
#endif
}

static const u16 sItemDropRates[ITEM_COUNT][7] = {
    {0x0100, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000},
    {0x00A0, 0x00E0, 0x0100, 0x0000, 0x0000, 0x0000, 0x0000},
    {0x0080, 0x0000, 0x0000, 0x0000, 0x00E0, 0x0100, 0x0000},
    {0x0060, 0x00A0, 0x0000, 0x0000, 0x0100, 0x0000, 0x0000},
    {0x006B, 0x009F, 0x00AF, 0x0000, 0x00EF, 0x00FF, 0x0100},
    {0x0000, 0x0060, 0x007F, 0x0000, 0x00DF, 0x00FF, 0x0100},
    {0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0100, 0x0000},
    {0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0100},
    {0x0000, 0x00E0, 0x0100, 0x0000, 0x0000, 0x0000, 0x0000},
};  // sItemDropRates[確率テーブル][itemID]

static const DiskNOs8 sMiddleBossDiskNo[8] = {
    DISK_ELF_ILETHAS,
    DISK_ELF_HANMARBO,
    DISK_ELF_ARCHIL,
    DISK_ELF_ANATER,
    DISK_ELF_KYNITE,
    DISK_TOP_GABYOALL,
    DISK_ULTIMA_FOOT,
    DISK_ELF_HANMARJI,
};

static const ALIGNED(2) DiskDrop sEnemyDiskDrops[42] = {
    // Space Craft
    {
     stageID : ST_SPACECRAFT,
     mapID : ST_SPACECRAFT,
     killCountIdx : PVAR_KILL_COUNT,
     type : ENTITY_ENEMY,
     id : ENEMY_GRAND_CANNON,
     kind : -1,
     count : 5,
     diskNo : DISK_GRAND_CANNON,
     },
    {
     stageID : ST_SPACECRAFT,
     mapID : ST_SPACECRAFT,
     killCountIdx : PVAR_KILL_COUNT + 1,
     type : ENTITY_ENEMY,
     id : ENEMY_SHRIMPORIN,
     kind : -1,
     count : 3,
     diskNo : DISK_SHRIMPOLIN,
     },
    {
     stageID : ST_SPACECRAFT,
     mapID : ST_SPACECRAFT,
     killCountIdx : PVAR_KILL_COUNT + 2,
     type : ENTITY_ENEMY,
     id : ENEMY_BATRING,
     kind : -1,
     count : 4,
     diskNo : DISK_BATRING,
     },
    {
     stageID : ST_SPACECRAFT,
     mapID : ST_SPACECRAFT,
     killCountIdx : PVAR_KILL_COUNT + 3,
     type : ENTITY_ENEMY,
     id : ENEMY_SHOTCOUNTER,
     kind : -1,
     count : 4,
     diskNo : DISK_SHOTCOUNTER,
     },

    // Volcano
    {
     stageID : ST_VOLCANO,
     mapID : ST_VOLCANO,
     killCountIdx : PVAR_KILL_COUNT + 4,
     type : ENTITY_ENEMY,
     id : ENEMY_VOLCAIRE,
     kind : -1,
     count : 3,
     diskNo : DISK_VOLCAIRE,
     },
    {
     stageID : ST_VOLCANO,
     mapID : ST_VOLCANO,
     killCountIdx : PVAR_KILL_COUNT + 5,
     type : ENTITY_ENEMY,
     id : ENEMY_LAMPLORT,
     kind : -1,
     count : 4,
     diskNo : DISK_LAMPLORT,
     },
    {
     stageID : ST_VOLCANO,
     mapID : ST_VOLCANO,
     killCountIdx : PVAR_KILL_COUNT + 6,
     type : ENTITY_ENEMY,
     id : ENEMY_CROSSBYNE,
     kind : -1,
     count : 10,
     diskNo : DISK_CROSSBYNE,
     },

    // Ocean
    {
     stageID : ST_OCEAN,
     mapID : ST_OCEAN,
     killCountIdx : PVAR_KILL_COUNT + 7,
     type : ENTITY_ENEMY,
     id : ENEMY_SHELLUNO,
     kind : -1,
     count : 4,
     diskNo : DISK_SHELLUNO,
     },
    {
     stageID : ST_OCEAN,
     mapID : ST_OCEAN,
     killCountIdx : PVAR_KILL_COUNT + 8,
     type : ENTITY_SOLID,
     id : SOLID_ICEBON,
     kind : -1,
     count : 3,
     diskNo : DISK_ICEBON,
     },
    {
     stageID : ST_OCEAN,
     mapID : ST_OCEAN,
     killCountIdx : PVAR_KILL_COUNT + 9,
     type : ENTITY_ENEMY,
     id : ENEMY_SHARKSEAL_X,
     kind : -1,
     count : 4,
     diskNo : DISK_SHARKSEAL_X,
     },

    // Repair Factory
    {
     stageID : ST_REPAIR_FACTORY,
     mapID : ST_REPAIR_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 10,
     type : ENTITY_ENEMY,
     id : ENEMY_LEMMINGLES_NEST,
     kind : -1,
     count : 3,
     diskNo : DISK_ELF_GAMBUL,
     },
    {
     stageID : ST_REPAIR_FACTORY,
     mapID : ST_REPAIR_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 11,
     type : ENTITY_ENEMY,
     id : 55,
     kind : -1,
     count : 5,
     diskNo : DISK_DEATHLOCK,
     },
    {
     stageID : ST_REPAIR_FACTORY,
     mapID : ST_REPAIR_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 12,
     type : ENTITY_ENEMY,
     id : ENEMY_LEMMINGLES,
     kind : -1,
     count : 5,
     diskNo : DISK_LEMMINGLES,
     },

    // Old residential
    {
     stageID : ST_OLD_RESIDENTIAL,
     mapID : ST_OLD_RESIDENTIAL,
     killCountIdx : PVAR_KILL_COUNT + 13,
     type : ENTITY_ENEMY,
     id : ENEMY_PILLER_CANNON,
     kind : -1,
     count : 3,
     diskNo : DISK_PILLAR_CANNON,
     },
    {
     stageID : ST_OLD_RESIDENTIAL,
     mapID : ST_OLD_RESIDENTIAL,
     killCountIdx : PVAR_KILL_COUNT + 14,
     type : ENTITY_ENEMY,
     id : ENEMY_SEIMERAN,
     kind : 0,    // 本体のみカウント
      count : 5,
     diskNo : DISK_SEIMERAN,
     },

    // Missile factory
    {
     stageID : ST_MISSILE_FACTORY,
     mapID : ST_MISSILE_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 15,
     type : ENTITY_ENEMY,
     id : ENEMY_GENERATOR_CANNON,
     kind : 1,
     count : 6,
     diskNo : DISK_098_150EC,
     },
    {
     stageID : ST_MISSILE_FACTORY,
     mapID : ST_MISSILE_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 16,
     type : ENTITY_ENEMY,
     id : ENEMY_P_GUARDIAN,
     kind : -1,
     count : 4,
     diskNo : DISK_PANTHEON_GUARDIAN,
     },
    {
     stageID : ST_MISSILE_FACTORY,
     mapID : ST_MISSILE_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 17,
     type : ENTITY_ENEMY,
     id : ENEMY_GENERATOR_CANNON,
     kind : 0,
     count : 3,
     diskNo : DISK_GENERATOR_CANNON,
     },
    {
     stageID : ST_MISSILE_FACTORY,
     mapID : ST_MISSILE_FACTORY,
     killCountIdx : PVAR_KILL_COUNT + 18,
     type : ENTITY_ENEMY,
     id : ENEMY_EYE_CANNON,
     kind : -1,
     count : 4,
     diskNo : DISK_EYE_CANNON,
     },

    // Twilight desert
    {
     stageID : ST_TWILIGHT_DESERT,
     mapID : ST_TWILIGHT_DESERT,
     killCountIdx : PVAR_KILL_COUNT + 19,
     type : ENTITY_ENEMY,
     id : ENEMY_CARRYBEE_G,
     kind : -1,
     count : 2,
     diskNo : DISK_ELF_SHUTHAS,
     },
    {
     stageID : ST_TWILIGHT_DESERT,
     mapID : ST_TWILIGHT_DESERT,
     killCountIdx : PVAR_KILL_COUNT + 20,
     type : ENTITY_ENEMY,
     id : ENEMY_SHRIMPORIN,
     kind : -1,
     count : 5,
     diskNo : DISK_ELF_ACOOI,
     },
    {
     stageID : ST_TWILIGHT_DESERT,
     mapID : ST_TWILIGHT_DESERT,
     killCountIdx : PVAR_KILL_COUNT + 21,
     type : ENTITY_ENEMY,
     id : ENEMY_FLOPPER,
     kind : -1,
     count : 5,
     diskNo : DISK_FLOPPER,
     },
    {
     stageID : ST_TWILIGHT_DESERT,
     mapID : ST_TWILIGHT_DESERT,
     killCountIdx : PVAR_KILL_COUNT + 22,
     type : ENTITY_ENEMY,
     id : ENEMY_PURPLE_NERPLE,
     kind : -1,
     count : 5,
     diskNo : DISK_PURPLENERPLE,
     },

    // Anatre forest
    {
     stageID : ST_ANATRE_FOREST,
     mapID : ST_ANATRE_FOREST,
     killCountIdx : PVAR_KILL_COUNT + 23,
     type : ENTITY_ENEMY,
     id : ENEMY_TILE_CANNON,
     kind : -1,
     count : 7,
     diskNo : DISK_TILE_CANNON,
     },
    {
     stageID : ST_ANATRE_FOREST,
     mapID : ST_ANATRE_FOREST,
     killCountIdx : PVAR_KILL_COUNT + 24,
     type : ENTITY_ENEMY,
     id : ENEMY_MELLNET,
     kind : -1,
     count : 5,
     diskNo : DISK_MELLNET,
     },

    // Ice base
    {
     stageID : ST_ICE_BASE,
     mapID : ST_ICE_BASE,
     killCountIdx : PVAR_KILL_COUNT + 25,
     type : ENTITY_ENEMY,
     id : ENEMY_P_AQUA,
     kind : -1,
     count : 3,
     diskNo : DISK_PANTHEON_AQUA,
     },
    {
     stageID : ST_ICE_BASE,
     mapID : ST_ICE_BASE,
     killCountIdx : PVAR_KILL_COUNT + 26,
     type : ENTITY_ENEMY,
     id : ENEMY_GYRO_CANNON,
     kind : -1,
     count : 3,
     diskNo : DISK_GYRO_CANNON,
     },
    {
     stageID : ST_ICE_BASE,
     mapID : ST_ICE_BASE,
     killCountIdx : PVAR_KILL_COUNT + 27,
     type : ENTITY_SOLID,
     id : SOLID_HEAVY_CANNON,
     kind : -1,
     count : 4,
     diskNo : DISK_HEAVY_CANNON,
     },

    // Area X-2
    {
     stageID : ST_AREA_X2,
     mapID : ST_AREA_X2,
     killCountIdx : PVAR_KILL_COUNT + 28,
     type : ENTITY_ENEMY,
     id : ENEMY_CAPSULE_CANNON,
     kind : -1,
     count : 4,
     diskNo : DISK_CAPSULE_CANNON,
     },

    // Energy facility
    {
     stageID : ST_E_FACILITY,
     mapID : ST_E_FACILITY,
     killCountIdx : PVAR_KILL_COUNT + 29,
     type : ENTITY_ENEMY,
     id : ENEMY_SNAKECORD,
     kind : -1,
     count : 4,
     diskNo : DISK_SNAKECORD,
     },
    {
     stageID : ST_E_FACILITY,
     mapID : ST_E_FACILITY,
     killCountIdx : PVAR_KILL_COUNT + 30,
     type : ENTITY_ENEMY,
     id : ENEMY_MOTHJIRO,
     kind : -1,
     count : 9,
     diskNo : DISK_MOTHJIRO,
     },

    // Snowy plains
    {
     stageID : ST_SNOWY_PLAINS,
     mapID : ST_SNOWY_PLAINS,
     killCountIdx : PVAR_KILL_COUNT + 31,
     type : ENTITY_ENEMY,
     id : ENEMY_WORMER_SNOW_BALL,
     kind : -1,
     count : 5,
     diskNo : DISK_ELF_CLOPPE,
     },
    {
     stageID : ST_SNOWY_PLAINS,
     mapID : ST_SNOWY_PLAINS,
     killCountIdx : PVAR_KILL_COUNT + 32,
     type : ENTITY_ENEMY,
     id : ENEMY_P_BASE,
     kind : -1,
     count : 4,
     diskNo : DISK_PANTHEON_BASE,
     },
    {
     stageID : ST_SNOWY_PLAINS,
     mapID : ST_SNOWY_PLAINS,
     killCountIdx : PVAR_KILL_COUNT + 33,
     type : ENTITY_ENEMY,
     id : ENEMY_SHELLCRAWLER,
     kind : -1,
     count : 4,
     diskNo : DISK_SHELLCRAWLER,
     },

    // Giant elevator
    {
     stageID : ST_GIANT_ELEVATOR,
     mapID : ST_GIANT_ELEVATOR,
     killCountIdx : PVAR_KILL_COUNT + 34,
     type : ENTITY_ENEMY,
     id : ENEMY_P_FIST,
     kind : -1,
     count : 5,
     diskNo : DISK_PANTHEON_FIST,
     },
    {
     stageID : ST_GIANT_ELEVATOR,
     mapID : ST_GIANT_ELEVATOR,
     killCountIdx : PVAR_KILL_COUNT + 35,
     type : ENTITY_ENEMY,
     id : ENEMY_SHOTLOID,
     kind : -1,
     count : 6,
     diskNo : DISK_SHOTLOID,
     },
    {
     stageID : ST_GIANT_ELEVATOR,
     mapID : ST_GIANT_ELEVATOR,
     killCountIdx : PVAR_KILL_COUNT + 36,
     type : ENTITY_ENEMY,
     id : ENEMY_CATTATANK,
     kind : -1,
     count : 5,
     diskNo : DISK_CATTATANK,
     },

    // Sub arcadia
    {
     stageID : ST_SUB_ARCADIA,
     mapID : ST_SUB_ARCADIA,
     killCountIdx : PVAR_KILL_COUNT + 37,
     type : ENTITY_ENEMY,
     id : ENEMY_CLAVEKER,
     kind : -1,
     count : 5,
     diskNo : DISK_CLAVEKER,
     },
    {
     stageID : ST_SUB_ARCADIA,
     mapID : ST_SUB_ARCADIA,
     killCountIdx : PVAR_KILL_COUNT + 38,
     type : ENTITY_ENEMY,
     id : ENEMY_PETATRIA,
     kind : -1,
     count : 3,
     diskNo : DISK_PETATRIA,
     },
    {
     stageID : ST_SUB_ARCADIA,
     mapID : ST_SUB_ARCADIA,
     killCountIdx : PVAR_KILL_COUNT + 39,
     type : ENTITY_ENEMY,
     id : ENEMY_CANNON_HOPPER,
     kind : -1,
     count : 5,
     diskNo : DISK_CANNONHOPPER,
     },

    // Weil's labo
    {
     stageID : ST_WEILS_LABO,
     mapID : ST_WEILS_LABO,
     killCountIdx : PVAR_KILL_COUNT + 40,
     type : ENTITY_ENEMY,
     id : ENEMY_P_HUNTER,
     kind : -1,
     count : 5,
     diskNo : DISK_PANTHEON_HUNTER,
     },
    // 終端
    {
     stageID : -1,
     mapID : -1,
     killCountIdx : -1,
     type : -1,
     id : -1,
     kind : -1,
     count : 0,
     diskNo : 0,
     },
};

static const u8 sStageEnemyDiskDrops[STAGE_COUNT] = {0, 0, 4, 7, 10, 13, 15, 19, 23, 25, 28, 29, 31, 34, 34, 37, 40, 0};
