#include "cyberelf.h"

#include <string.h>

#include "angle.h"
#include "camera.h"
#include "cyberelf_collection.h"
#include "enemy.h"
#include "entity.h"
#include "entity_system.h"
#include "global.h"
#include "player.h"
#include "stagerun.h"
#include "trig.h"
#include "world.h"

EntityHeader* gElfHeaderPtr;  // 0x020302F8
u8* gElfFlags;                // 0x020302FC, -> GameState.save.elf

static MotionID sElfActions[3] = {69, 99, 129};  // 0x080FF154

enum CyberElfCategory {
  ELF_NURSE = 0,
  ELF_ANIMAL = 1,
  ELF_HACKER = 2,
};

extern const ElfRoutine gMaxHPElfRoutine;
extern const ElfRoutine gRecoverElfRoutine;
extern const ElfRoutine gNurseBRoutine;
extern const ElfRoutine gNurseBBarrierRoutine;
extern const ElfRoutine gNurseERoutine;
extern const ElfRoutine gElf5Routine;
extern const ElfRoutine gStageEffectElfRoutine;
extern const ElfRoutine gPowerUpElfRoutine;
extern const ElfRoutine gFollowerElfRoutine;
extern const ElfRoutine gSeaOtterElfRoutine;
extern const ElfRoutine gShooterElfRoutine;
extern const ElfRoutine gShooterShotRoutine;
extern const ElfRoutine gBirdElfRoutine;

const ElfRoutine* const gElfFnTable[13] = {
    [CYBERELF_MAX_HP] = &gMaxHPElfRoutine,
    [CYBERELF_RECOVER] = &gRecoverElfRoutine,
    [CYBERELF_NURSE_B] = &gNurseBRoutine,
    [CYBERELF_NURSE_B_BARRIER] = &gNurseBBarrierRoutine,
    [CYBERELF_NURSE_E] = &gNurseERoutine,
    [CYBERELF_5] = &gElf5Routine,
    [CYBERELF_STAGE_EFFECT] = &gStageEffectElfRoutine,
    [CYBERELF_POWER_UP] = &gPowerUpElfRoutine,
    [CYBERELF_FOLLOWER] = &gFollowerElfRoutine,
    [CYBERELF_SEA_OTTER] = &gSeaOtterElfRoutine,
    [CYBERELF_SHOOTER] = &gShooterElfRoutine,
    [CYBERELF_SHOOTER_SHOT] = &gShooterShotRoutine,
    [CYBERELF_BIRD] = &gBirdElfRoutine,
};

void InitElfHeader(EntityHeader* h, CyberElf* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_ELF, (Entity*)p, sizeof(CyberElf), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gElfHeaderPtr = h;
}

void DeleteElf(Entity* p) {
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// p の次から (p が NULL なら先頭から) 種類が id のサイバーエルフを探す, 見つからなければ NULL
static Entity* UNUSED CyberElf_FindNext(u8 id, Entity* p) {
  Entity* tail = (Entity*)&gElfHeaderPtr->tail;

  if (p == NULL) {
    p = tail;
  }
  while ((p = p->next) != tail) {
    if (p->id == id) {
      break;
    }
  }

  if (p != tail) {
    return p;
  }
  return NULL;
}

static Enemy* CyberElf_FindNearestEnemy(Coords32* c) {
  Enemy* p = (Enemy*)GetNearestEntity(gEnemyHeaderPtr, c);
  if (p == NULL) {
    return NULL;
  }
  return p;
}

static Entity* UNUSED CyberElf_FindNearestBoss(Coords32* c) {
  Entity* p = GetNearestEntity(gBossHeaderPtr, c);
  if (p == NULL) {
    return NULL;
  }
  return p;
}

void CyberElf_ForEach(ElfFunc fn) {
  EntityHeader* h = gElfHeaderPtr;
  Entity* p = GetEntityList(h);

  while (p != (Entity*)&h->tail) {
    fn((CyberElf*)p);
    p = GetNextEntity(h);
  }
}

// base + offset が target に着くまで, offset を speed ずつ target に近づける, 着いたら TRUE を返す
bool8 CyberElf_MoveOffsetToward(Coords32* offset, Coords32* base, Coords32* target, u8* angle, s16 speed) {
  s32 x = base->x + offset->x;
  s32 y = base->y + offset->y;
  s32 dx = target->x - x;
  s32 dy = target->y - y;
  if (((u32)(dx + speed) <= speed * 2) && ((u32)(dy + speed) <= speed * 2) && (dx * dx + dy * dy <= speed * speed)) {
    return TRUE;
  }
  *angle = CalcAngle(dx, dy);
  offset->x += Q8_MUL_FLOOR(speed, COS(*angle));
  offset->y += Q8_MUL_FLOOR(speed, SIN(*angle));
  return FALSE;
}

static const u8 sEnemyStopConditions[68];

// c とその左右 120 ピクセルの位置で近くの敵を探し, 画面内にいて動きを止められる種類の敵を返す
Enemy* CyberElf_FindStoppableEnemy(Coords32* c) {
  u8 i;
  Coords32 pos;
  Enemy* e;
  for (i = 0; i < 3; i++) {
    if (i == 0) {
      pos = *c;
    } else if (i == 1) {
      pos.x = c->x + PIXEL(120);
    } else {
      pos.x = c->x - PIXEL(120);
    }
    e = CyberElf_FindNearestEnemy(&pos);
    if (e->id < ARRAY_COUNT(sEnemyStopConditions)) {
      if (sEnemyStopConditions[e->id] == 0xFF) {
        e = NULL;
      } else if (Camera_GetDistance(CAM, &e->pos) != 0) {
        e = NULL;
      } else if (sEnemyStopConditions[e->id] >= 0xFE) {
        // どの状態でも止められる
      } else if (e->id == ENEMY_SHRIMPORIN) {
        if (e->work[0] == 2 || e->work[0] > 4) e = NULL;
      } else if (e->id == ENEMY_PURPLE_NERPLE) {
        if (e->work[0] == 1 || e->work[0] == 2) e = NULL;
      } else if (e->id == ENEMY_SEIMERAN) {
        if (e->work[0] > 1) e = NULL;
      } else if (sEnemyStopConditions[e->id] != e->work[0]) {
        e = NULL;
      }
    } else {
      e = NULL;
    }
    if (e != NULL) break;
  }
  return e;
}

// サイバーエルフが狙う敵の位置として, 当たり判定の位置 (一部の敵は決まった位置) を返す
Coords32 CyberElf_GetEnemyTargetPoint(Entity* p) {
  Coords32 c;
  Rect r = (((Enemy*)p)->body.hitboxDefs)->range;
  if (p->id == ENEMY_TOP_GABYOALL) {
    switch (p->work[0]) {
      case 0:
      case 1: {
        r.x = 0, r.y = -PIXEL(8);
        break;
      }
      case 2:
      case 3: {
        r.x = PIXEL(8), r.y = 0;
        break;
      }
    }
  } else if (p->id == ENEMY_LAMPLORT) {
    r.x = 0, r.y = -PIXEL(13);
  } else if (p->id == ENEMY_P_BASE) {
    r.x = 0, r.y = -PIXEL(20);
  }
  if (p->flags & X_FLIP) {
    c.x = p->pos.x - r.x;
  } else {
    c.x = p->pos.x + r.x;
  }
  if (p->flags & Y_FLIP) {
    c.y = p->pos.y - r.y;
  } else {
    c.y = p->pos.y + r.y;
  }
  return c;
}

Entity* CreateShooterElf(Player* z, u8 variant, bool8 upgraded, u8 _);

void CyberElf_CreateSatelite(Player* z, CyberElfID e, bool8 isSatelite2) {
  if (e == 0xFF) {
    return;
  }
  if (e <= 0x1a) {
    if (e <= 0x16) {
      CreateFollowerElf(z, 0, 0, isSatelite2);
    } else if (e <= 0x18) {
      CreateNurseBElf(z, 0, ((ElfFlagsBits*)&gElfFlags[e])->upgraded, isSatelite2);
    } else {
      CreateNurseEElf(z, 0, ((ElfFlagsBits*)&gElfFlags[e])->upgraded, isSatelite2);
    }
  } else if (e <= 0x27) {
    if (e <= 0x1f) {
      CreateFollowerElf(z, 1, 0, isSatelite2);
    } else if (e <= 0x21) {
      CreateBirdElf(z, 0, 0, isSatelite2);
    } else if (e <= 0x23) {
      CreateSeaotterElf(z, 0, 0, isSatelite2);
    } else if (e <= 0x25) {
      CreateShooterElf(z, SHOOTER_SHOT_STRAIGHT, ((ElfFlagsBits*)&gElfFlags[e])->upgraded, isSatelite2);
    } else {
      CreateShooterElf(z, SHOOTER_SHOT_BOMB, 0, isSatelite2);
    }
  } else {
    CreateFollowerElf(z, 2, 0, isSatelite2);
  }
}

bool8 CyberElf_AreAllUnlocked(Player* _) {
  u8 i;
  for (i = 0; i < CYBERELF_LENGTH; i++) {
    if (!(gElfFlags[i] & ELF_FLAG_UNLOCKED)) {
      return FALSE;
    }
  }
  return TRUE;
}

// 全部のエルフを育てきってるか(称号エルフブリーダーの条件を満たしているか)
bool8 CyberElf_AreAllGrown(Player* _) {
  u8 i = 0;
  const ElfBreedInfo* info = gElfBreedInfo;
  u8* avail = gElfFlags;

  for (; i < CYBERELF_LENGTH; i++) {
    u32 a = (u32)info[i].attr.raw << 29;
    u32 b = *(u32*)(avail + i) << 27;
    if ((a >> 29) != (b >> 30)) {
      return FALSE;
    }
    if ((((u32)info[i].attr.raw << 26) >> 29) == ELF_UPGRADE_POWER && (avail[i] & ELF_FLAG_UPGRADED) == 0) {
      return FALSE;
    }
  }
  return TRUE;
}

// リザルトでのエルフ減点を計算
u8 CyberElf_CalcPenalty(Player* z) {
  u16 penalty = 0;

  if ((ZERO_B4(z)->status).playerGameMode == GAMEMODE_ULTIMATE) {
    penalty = (ZERO_B4(z)->status).fusions;
    (ZERO_B4(z)->status).fusions = 0;
  } else {
    if (gElfFlags[0] & ELF_FLAG_USED) penalty = 5;
    if (gElfFlags[1] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[2] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[3] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[4] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[5] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[6] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[27] & ELF_FLAG_USED) penalty += 5;
    if (gElfFlags[28] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[29] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[30] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[31] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[40] & ELF_FLAG_USED) penalty += 5;
    if (gElfFlags[41] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[42] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[43] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[44] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[45] & ELF_FLAG_USED) penalty += 2;
    if (gElfFlags[46] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[47] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[48] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[49] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[50] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[51] & ELF_FLAG_USED) penalty += 1;
    if (gElfFlags[52] & ELF_FLAG_USED) penalty += 1;
    penalty += (ZERO_B4(z)->status).fusions;
    (ZERO_B4(z)->status).fusions = 0;
  }

  if (penalty > 115) {
    penalty = 115;
  }
  return penalty;
}

/**
 * @param category see CyberElfCategory
 */
MotionID CyberElf_GetMotion(u8 category) {
  u16 buf[3];
  u8* flags;
  memcpy(buf, sElfActions, sizeof(buf));
  flags = gSystemSaveData.flags;
  if ((flags[buf[category] >> 3] >> (buf[category] & 7)) & 1) {
    return ((CM144_CYBERELF_NURSE << 8) + 1) + ((u16)category << 8);
  } else {
    return (CM144_CYBERELF_NURSE << 8) + ((u16)category << 8);
  }
}

// 立ち止まっていると回復するエルフのためのチェック関数
bool8 CyberElf_CheckPlayerStandStill(Player* z) {
  if (!((ZERO_B4(z)->input).raw & KEY_EVENT) && ((gWorld.map.id & 0x7F) != ST_BASE)) {
    return TRUE;
  }
  return FALSE;
}

void CyberElf_ResetFlags(void* p) {
  gElfFlags = p;
  MemFill32(0, p, 76);
}

void CyberElf_ResetFlagsHard(void* p) {
  gElfFlags = p;
  MemFill32(0, p, 76);
}

// アルティメットモード用に全エルフを解放し, 効果が永続するエルフは使用済みで育ちきった状態にする
// 残差は &gElfBreedInfo[i] の計算で添字と表のアドレスの順が逆, 直接添字, info = gElfBreedInfo; info = &info[i] (レジスタだけ違う), infos ローカルは試済
NON_MATCH void CyberElf_UnlockAllForUltimate(void* p) {
#ifdef NONMATCHING_C
  u8 i;
  gElfFlags = p;
  MemFill32(0, p, 76);
  for (i = 0; i < CYBERELF_LENGTH; i++) {
    gElfFlags[i] |= ELF_FLAG_UNLOCKED;
    if (CyberElf_IsPermanent(i)) {
      const ElfBreedInfo* info;
      gElfFlags[i] |= ELF_FLAG_USED;
      info = gElfBreedInfo + i;
      if (info->attr.bits.growthSteps == 1) {
        ((ElfFlagsBits*)&gElfFlags[i])->growth++;
      }
      if (info->attr.bits.growthSteps == 2) {
        ((ElfFlagsBits*)&gElfFlags[i])->growth++;
        ((ElfFlagsBits*)&gElfFlags[i])->growth++;
      }
    }
  }
#else
  INCFUNC("asm/func/CyberElf_UnlockAllForUltimate.inc");
#endif
}

// 効果が永続するエルフか (使っても使命を終えない), フュージョンとサテライトを切り替えられるエルフと, 使うとサブタンクになる ELF_ARTAN, ELF_ZICTAN
bool8 CyberElf_IsPermanent(CyberElfID n) {
  register u8 m asm("r3") = n;  // m = n;
  const ElfBreedInfo* infos = gElfBreedInfo;
  if (((infos[n].attr.raw >> 7) == 0) && (n != ELF_ARTAN) && (m != ELF_ZICTAN)) {
    return FALSE;
  }
  return TRUE;
}

// 敵の種類ごとの, サイバーエルフで動きを止められる条件, 0xFF: 止められない, 0xFE: いつでも止められる, それ以外: work[0] がこの値のときだけ止められる
static const u8 sEnemyStopConditions[68] = {
    0xFE, 0xFE, 0xFF, 0xFE, 0xFE, 0xFF, 0xFE, 0x00, 0xFF, 0xFE, 0xFE, 0xFE, 0xFF, 0xFE, 0xFE, 0xFE, 0xFF, 0xFF, 0xFE, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0xFE, 0xFF, 0xFE, 0xFF, 0xFF, 0xFF, 0xFE, 0xFE, 0xFE, 0xFF,
    0xFF, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, 0xFF, 0xFE, 0xFE, 0xFF, 0xFF, 0xFE, 0xFE, 0xFE, 0xFF, 0xFE, 0xFF, 0xFF, 0xFE, 0xFF, 0xFE, 0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0xFE, 0xFF, 0xFE, 0xFE, 0xFE, 0xFE,
};

const u16 gElfEcCosts[12][3] = {
    {0,   300, 0  },
    {0,   400, 0  },
    {100, 70,  0  },
    {100, 150, 0  },
    {100, 200, 0  },
    {100, 250, 0  },
    {100, 300, 0  },
    {200, 150, 0  },
    {200, 200, 0  },
    {200, 250, 0  },
    {300, 200, 500},
    {300, 300, 700},
};

const ElfBreedInfo gElfBreedInfo[CYBERELF_LENGTH] = {
    [ELF_MARTINA] = {{0x8A}, CYBERELF_MAX_HP,       MAX_HP_ELF_DOUBLE,          11},
    [ELF_MILVY] = {{0x89}, CYBERELF_MAX_HP,       MAX_HP_ELF_PLUS4,           9 },
    [ELF_ELPHY] = {{0x89}, CYBERELF_MAX_HP,       MAX_HP_ELF_PLUS4,           9 },
    [ELF_SYLPHY] = {{0x89}, CYBERELF_MAX_HP,       MAX_HP_ELF_PLUS4,           9 },
    [ELF_RILPHY] = {{0x89}, CYBERELF_MAX_HP,       MAX_HP_ELF_PLUS4,           9 },
    [ELF_ARTAN] = {{0x01}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          1 },
    [ELF_ZICTAN] = {{0x01}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          1 },
    [ELF_MOTT] = {{0x11}, CYBERELF_POWER_UP,     POWER_UP_ELF_HEAD,          4 },
    [ELF_DOTT] = {{0x11}, CYBERELF_POWER_UP,     POWER_UP_ELF_HEAD,          4 },
    [ELF_CURIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_LURIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_SURIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_TIRIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_YURIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_BERIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_WILIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_CYLIPH] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_PARTIAL,        2 },
    [ELF_SNOQ] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_FULL,           2 },
    [ELF_MATHIQ] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_FULL,           2 },
    [ELF_MIYAQ] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_FULL,           2 },
    [ELF_AJIQ] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_FULL,           2 },
    [ELF_DOBUQ] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_FULL,           2 },
    [ELF_MULAQ] = {{0x10}, CYBERELF_RECOVER,      RECOVER_ELF_FULL,           2 },
    [ELF_MAILLA] = {{0x50}, CYBERELF_NURSE_B,      0,                          2 },
    [ELF_MIULLA] = {{0x50}, CYBERELF_NURSE_B,      0,                          2 },
    [ELF_CLOPPE] = {{0x50}, CYBERELF_NURSE_E,      0,                          2 },
    [ELF_SLOPPE] = {{0x50}, CYBERELF_NURSE_E,      0,                          2 },
    [ELF_PUTITE] = {{0x8A}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          10},
    [ELF_BALETTE] = {{0x89}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          6 },
    [ELF_MAYA] = {{0x89}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_KWAPPA] = {{0x89}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          8 },
    [ELF_GAMBUL] = {{0x89}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          5 },
    [ELF_BIRAID] = {{0x40}, CYBERELF_BIRD,         0,                          0 },
    [ELF_BIRLEAF] = {{0x40}, CYBERELF_BIRD,         0,                          0 },
    [ELF_PITAPAH] = {{0x40}, CYBERELF_SEA_OTTER,    0,                          0 },
    [ELF_PITAPUH] = {{0x40}, CYBERELF_SEA_OTTER,    0,                          0 },
    [ELF_BEETACK] = {{0x50}, CYBERELF_SHOOTER,      0,                          2 }, // サテライト専用なので kind, variant は使われない
    [ELF_BEENIPE] = {{0x50}, CYBERELF_SHOOTER,      0,                          2 }, // サテライト専用なので kind, variant は使われない
    [ELF_ARCHIM] = {{0x40}, CYBERELF_SHOOTER,      0,                          0 }, // サテライト専用なので kind, variant は使われない
    [ELF_ARCHIL] = {{0x40}, CYBERELF_SHOOTER,      0,                          0 }, // サテライト専用なので kind, variant は使われない
    [ELF_BYSE] = {{0x8A}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_ITEM_DOUBLE,   10},
    [ELF_DYLPHINA] = {{0x88}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_ITEM_DROP,     10},
    [ELF_LIZETUS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_COTTUS] = {{0x89}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          3 },
    [ELF_SHUTHAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_MALTHAS] = {{0x89}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          7 },
    [ELF_ILETHAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_ENETHAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_BUSRAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_SABRAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_RODERAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_BOOMERAS] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          2 },
    [ELF_CLOKKLE] = {{0x88}, CYBERELF_POWER_UP,     POWER_UP_ELF_BODY,          7 },
    [ELF_METORAS] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_METTAUR,       0 },
    [ELF_METORIKA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_METTAUR,       0 },
    [ELF_METORPH] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_METTAUR,       0 },
    [ELF_METELLA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_METTAUR,       0 },
    [ELF_METEROM] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_METTAUR,       0 },
    [ELF_KYNITE] = {{0x01}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_ERASE_ENEMIES, 0 },
    [ELF_SURNITE] = {{0x01}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_ERASE_ENEMIES, 0 },
    [ELF_TENITE] = {{0x01}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_ERASE_ENEMIES, 0 },
    [ELF_STOPALLA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_TIME_STOP,     0 },
    [ELF_STOPINA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_TIME_STOP,     0 },
    [ELF_STOPULE] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_TIME_STOP,     0 },
    [ELF_STOPETA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_TIME_STOP,     0 },
    [ELF_STOPOSA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_TIME_STOP,     0 },
    [ELF_HANMARGA] = {{0x01}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_BOSS_HALF_HP,  0 },
    [ELF_HANMARJI] = {{0x01}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_BOSS_HALF_HP,  0 },
    [ELF_HANMARBO] = {{0x01}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_BOSS_HALF_HP,  0 },
    [ELF_AINA] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_RANK_A,        0 },
    [ELF_ACOOL] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_RANK_A,        0 },
    [ELF_ACHOON] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_RANK_A,        0 },
    [ELF_ANATER] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_RANK_A,        0 },
    [ELF_AWARNE] = {{0x00}, CYBERELF_STAGE_EFFECT, STAGE_EFFECT_RANK_A,        0 },
};
