#include "entity.h"
#include "entity_pool.h"
#include "game.h"
#include "global.h"
#include "vfx.h"

// シエルのミニゲーム「じゅえるイロイロ」で箱に同じ色のジュエルが 4 つたまったときの演出
typedef struct CielBonus {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  // props (16bytes, offset: 0x74..)
  u8 unk_74[8];  // 0x74
  u8 unk_7c;     // 0x7C
  u8 column;     // 0x7D, 箱の列, 色 (パレット) を決める
  u32 pad80;     // 0x80
} CielBonus;
static_assert(sizeof(CielBonus) == sizeof(VFX));

typedef void (*CielBonusFunc)(CielBonus*);

// Entity.work[0]
enum {
  CIEL_BONUS_ORB = 0,  // 4 つたまった箱から右上のスコアへ飛び, 着いたらスコアに 100 足して弾ける (CreateCielBonus)
  CIEL_BONUS_TRAIL,    // CIEL_BONUS_ORB が 10 フレームごとに落とす光
  CIEL_BONUS_BURST,    // CIEL_BONUS_ORB が着いたときに 5 方向へ散らす光
};

static void CielBonus_Init(CielBonus*);
static void CielBonus_Update(CielBonus*);
static void CielBonus_Die(CielBonus*);

const VFXRoutine gCielBonusRoutine = {
    [ENTITY_INIT] = (void*)CielBonus_Init,
    [ENTITY_UPDATE] = (void*)CielBonus_Update,
    [ENTITY_DIE] = (void*)CielBonus_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCielBonus(Entity* e, Coords32* c, u8 kind, u8 column) {
  CielBonus* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CIEL_BONUS);
    p->owner = e;
    p->pos = *c;
    p->work[0] = kind, p->work[1] = column;
  }
}

void CreateCielBonusLight(Coords32* c, u8 kind, u8 n, u8 column) {
  CielBonus* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CIEL_BONUS);
    p->pos = *c;
    p->work[0] = kind, p->work[1] = n;
    p->column = column;
  }
}

static void CielBonus_InitOrb(CielBonus*);
static void CielBonus_InitTrail(CielBonus*);
static void CielBonus_InitBurst(CielBonus*);

static void CielBonus_Init(CielBonus* p) {
  static const CielBonusFunc sCielBonusInitializers[3] = {
      CielBonus_InitOrb,
      CielBonus_InitTrail,
      CielBonus_InitBurst,
  };
  (sCielBonusInitializers[p->work[0]])(p);
}

static void CielBonus_UpdateOrb(CielBonus*);
static void CielBonus_UpdateTrail(CielBonus*);
static void CielBonus_UpdateBurst(CielBonus*);

static void CielBonus_Update(CielBonus* p) {
  static const CielBonusFunc sCielBonusUpdates[3] = {
      CielBonus_UpdateOrb,
      CielBonus_UpdateTrail,
      CielBonus_UpdateBurst,
  };
  (sCielBonusUpdates[p->work[0]])(p);
}

static void CielBonus_DieOrb(CielBonus*);
static void CielBonus_DieTrail(CielBonus*);
static void CielBonus_DieBurst(CielBonus*);

static void CielBonus_Die(CielBonus* p) {
  static const CielBonusFunc sCielBonusDeinitializers[3] = {
      CielBonus_DieOrb,
      CielBonus_DieTrail,
      CielBonus_DieBurst,
  };
  (sCielBonusDeinitializers[p->work[0]])(p);
}

static void CielBonus_InitOrb(CielBonus* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM234_UNK, 3));
  SET_FACING(p, FALSE);
  p->work[2] = 60;
  p->pos.x += PIXEL(16);
  p->pos.y += PIXEL(29);
  VELOCITY(p)->x = (PIXEL(208) - p->pos.x) / 60;
  VELOCITY(p)->y = 0;
  UNK_COORD(p)->y = -4;
  CielBonus_Update(p);
}

static void CielBonus_InitTrail(CielBonus* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM233_UNK, 11));
  SET_FACING(p, RANDOM(gRng) & 1);
  SET_YFLIP(p, RANDOM(gRng) & 1);
  ForceEntityPalette(p, p->column + 5);
  p->work[2] = 0x20;
  VELOCITY(p)->x = 0;
  VELOCITY(p)->y = 0x70;
  CielBonus_Update(p);
}

// work[1] 番目の向き (5 等分, 真上から) へ飛ばす
static void CielBonus_InitBurst(CielBonus* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM233_UNK, 11));
  SET_FACING(p, RANDOM(gRng) & 1);
  SET_YFLIP(p, RANDOM(gRng) & 1);
  ForceEntityPalette(p, p->column + 5);
  p->work[2] = 32;
  p->work[3] = (p->work[1] << 8) / 5 - 64;
  VELOCITY(p)->x = Q8_MUL_FLOOR(PIXEL(0.5), COS(p->work[3]));
  VELOCITY(p)->y = Q8_MUL_FLOOR(PIXEL(0.5), SIN(p->work[3]));
  UNK_COORD(p)->x = 4, UNK_COORD(p)->y = 4;
  CielBonus_Update(p);
}

// 光を落としながら飛び, 時間が来たらスコアに 100 足し, 光を散らして消える
static void CielBonus_UpdateOrb(CielBonus* p) {
  GameState* g = (GameState*)p->owner;
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += UNK_COORD(p)->y;
  if (p->work[2] % 10 == 0) {
    CreateCielBonusLight(&p->pos, CIEL_BONUS_TRAIL, 0, p->work[1]);
  }
  p->work[2]--;
  if (p->work[2] == 0xFF) {
    if ((&(g->scene).mg.ciel)->phase <= 3) {
      (&(g->scene).mg.ciel)->score += 100;
      if ((&(g->scene).mg.ciel)->score > 99999) {
        (&(g->scene).mg.ciel)->score = 99999;
      }
    }
    CreateCielBonusLight(&p->pos, CIEL_BONUS_BURST, 0, p->work[1]);
    CreateCielBonusLight(&p->pos, CIEL_BONUS_BURST, 1, p->work[1]);
    CreateCielBonusLight(&p->pos, CIEL_BONUS_BURST, 2, p->work[1]);
    CreateCielBonusLight(&p->pos, CIEL_BONUS_BURST, 3, p->work[1]);
    CreateCielBonusLight(&p->pos, CIEL_BONUS_BURST, 4, p->work[1]);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CielBonus_Die(p);
  }
}

static void CielBonus_UpdateTrail(CielBonus* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (p->work[2] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  p->work[2]--;
  if (p->work[2] == 0xFF) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CielBonus_Die(p);
  }
}

static void CielBonus_UpdateBurst(CielBonus* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->x += UNK_COORD(p)->x;
  VELOCITY(p)->y += UNK_COORD(p)->y;
  if (p->work[2] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  p->work[2]--;
  if (p->work[2] == 0xFF) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CielBonus_Die(p);
  }
}

static void CielBonus_DieOrb(CielBonus* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void CielBonus_DieTrail(CielBonus* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void CielBonus_DieBurst(CielBonus* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }
