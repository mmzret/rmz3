#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "vfx.h"

// 数値を 1 桁ごとに 1 体の VFX で並べて表示する (シエルのミニゲーム「じゅえるイロイロ」の右下のスコア, CielMinigame_Init)
// 親 (work[0] = 0) が桁の数だけ子 (work[0] = 1) を作り, 子が自分の桁の数字を親の左へ 8 ピクセルずつずらして出す

typedef struct CielScore {
  ENTITY_HDR;      // 0x00
  ENTITY_SPRITE;   // 0x28
  u32* value;      // 0x74, 表示する数値 (親だけ使う)
  u16 numTileNum;  // 0x78, 数字の絵 (OM232_CIEL_MINIGAME_PARTS) を読み込む先のタイル番号
  u8 numPalID;     // 0x7A, 数字の絵を読み込む先のパレット番号
  u8 digit;        // 0x7B, 親は桁の数, 子は自分の桁 (0 が一の位)
  u8 unk_7c[8];    // 0x7C
} CielScore;
static_assert(sizeof(CielScore) == sizeof(VFX));

typedef void (*CielScoreFunc)(CielScore*);

// Entity.work[0]
enum {
  CIEL_SCORE_NUMBER = 0,  // 親, 数値を持ち, 桁の数だけ子を作る, work[2] を 0 以外にすると子ごと消える, work[3] が 0 の間は子を隠す
  CIEL_SCORE_DIGIT,       // 子, 1 桁を表示する
};

static void CielScore_Init(CielScore*);
static void CielScore_Update(CielScore*);
static void CielScore_Die(CielScore*);

const VFXRoutine gCielScoreRoutine = {
    [ENTITY_INIT] = (void*)CielScore_Init,
    [ENTITY_UPDATE] = (void*)CielScore_Update,
    [ENTITY_DIE] = (void*)CielScore_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 数値 *value を digits 桁で (x, y) を一の位として表示する, 数字の絵は tileNum と palID に読み込む
Entity* CreateCielScore(s32 x, s32 y, u32* value, u16 tileNum, u8 palID, u8 digits, u8 showZeros) {
  CielScore* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CIEL_SCORE);
    p->pos.x = x;
    p->pos.y = y;
    p->value = value;
    p->numTileNum = tileNum;
    p->numPalID = palID;
    p->digit = digits;
    p->work[0] = CIEL_SCORE_NUMBER, p->work[1] = showZeros;
    LOAD_OBJECT_GRAPHIC_EX(OM232_CIEL_MINIGAME_PARTS, tileNum, palID);
  }
  return (Entity*)p;
}

static void CreateCielScoreDigit(Entity* parent, u8 digit, u8 showZeros) {
  CielScore* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CIEL_SCORE);
    p->owner = parent;
    p->digit = digit;
    p->work[0] = CIEL_SCORE_DIGIT, p->work[1] = showZeros;
  }
}

static void CielScore_InitNumber(CielScore*);
static void CielScore_InitDigit(CielScore*);

static void CielScore_Init(CielScore* p) {
  static const CielScoreFunc sCielScoreInitializers[] = {
      CielScore_InitNumber,
      CielScore_InitDigit,
  };
  (sCielScoreInitializers[p->work[0]])(p);
}

static void CielScore_UpdateNumber(CielScore*);
static void CielScore_UpdateDigit(CielScore*);

static void CielScore_Update(CielScore* p) {
  static const CielScoreFunc sCielScoreUpdates[] = {
      CielScore_UpdateNumber,
      CielScore_UpdateDigit,
  };
  (sCielScoreUpdates[p->work[0]])(p);
}

static void CielScore_DieNumber(CielScore*);
static void CielScore_DieDigit(CielScore*);

static void CielScore_Die(CielScore* p) {
  static const CielScoreFunc sCielScoreDeinitializers[] = {
      CielScore_DieNumber,
      CielScore_DieDigit,
  };
  (sCielScoreDeinitializers[p->work[0]])(p);
}

static void CielScore_InitNumber(CielScore* p) {
  u8 i;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  for (i = 0; i < p->digit; i++) {
    CreateCielScoreDigit((Entity*)p, i, p->work[1]);
  }
  p->work[2] = 0;
  p->work[3] = 1;
  CielScore_Update(p);
}

static void CielScore_InitDigit(CielScore* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  CielScore_Update(p);
}

static void CielScore_UpdateNumber(CielScore* p) {
  if (p->work[2] != 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CielScore_Die(p);
  }
}

// 親の数値から自分の桁の数字を出して親の左へ並べる, 一の位以外の 0 は work[1] (showZeros) が 0 なら隠す
static void CielScore_UpdateDigit(CielScore* p) {
  CielScore* parent = (CielScore*)p->owner;
  u32 n;
  u8 i;
  if (parent->mode[0] > ENTITY_UPDATE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CielScore_Die(p);
    return;
  }
  n = *parent->value;
  for (i = 0; i < p->digit; i++) {
    n /= 10;
  }
  n %= 10;
  if (n == 0 && p->digit != 0 && p->work[1] == 0) {
    p->flags &= ~DISPLAY;
    return;
  }
  if (parent->work[3]) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  SetSpriteAnimation(p, MOTION(OM232_CIEL_MINIGAME_PARTS, n));
  UpdateSpriteAnimation(p);
  p->pos.x = parent->pos.x - PIXEL(p->digit * 8);
  p->pos.y = parent->pos.y;
}

static void CielScore_DieNumber(CielScore* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void CielScore_DieDigit(CielScore* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }
