#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "motion.h"
#include "vfx.h"
#include "world_collision.h"

// 三日月の部品を伸び縮みや回転させて光らせる VFX, 作る経路が見当たらない
// セイバーウェーブと同じ三日月の部品を使う, 前作の光幻刃の演出の残骸かもしれない
typedef struct CrescentVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  struct {
    s8_8 x;
    s8_8 y;
  } mag;         // 0x74
  u32 unk;       // 0x78
  u8* unk_7c;    // 0x7C
  u8 unk_80[4];  // 0x80
} CrescentVFX;
static_assert(sizeof(CrescentVFX) == sizeof(VFX));

// CrescentVFX.work[0], 種類
#define CRESCENT_VFX_HORIZONTAL 0           // 横に伸びて細い横の筋になる
#define CRESCENT_VFX_VERTICAL 1             // 縦に伸びて細い縦の筋になる
#define CRESCENT_VFX_DIAGONAL_H 2           // 横の筋を 45 度傾けたもの
#define CRESCENT_VFX_DIAGONAL_V 3           // 縦の筋を 45 度傾けたもの
#define CRESCENT_VFX_DIAGONAL_H_CROSSING 4  // DIAGONAL_H と同じで, 消えるときに DIAGONAL_V を作って×になる
#define CRESCENT_VFX_DIAGONAL_V_CROSSING 5  // DIAGONAL_V と同じで, 消えるときに DIAGONAL_H を作って×になる
#define CRESCENT_VFX_PLUS 6                 // 毎フレーム縦横が入れ替わり, ＋の形に瞬く
#define CRESCENT_VFX_X 7                    // PLUS を 45 度傾けたもの, ×の形に瞬く
#define CRESCENT_VFX_TWINKLE_SMALL 8        // 小さな光が向きを変えながら縮む
#define CRESCENT_VFX_TWINKLE_MEDIUM 9
#define CRESCENT_VFX_TWINKLE_LARGE 10

typedef void (*CrescentVFXFunc)(CrescentVFX*);

static void CrescentVFX_Init(CrescentVFX*);
static void CrescentVFX_Update(CrescentVFX*);
static void CrescentVFX_Die(CrescentVFX*);

const VFXRoutine gCrescentVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)CrescentVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)CrescentVFX_Update,
    [ENTITY_DIE] = (VFXFunc)CrescentVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

static void CreateCrescentVFX(s32 x, s32 y, u8 param_3) {
  CrescentVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CRESCENT);
    p->work[0] = param_3, p->work[1] = param_3;
    p->pos.x = x, p->pos.y = y;
  }
}

static void CrescentVFX_InitHorizontal(CrescentVFX*);
static void CrescentVFX_InitVertical(CrescentVFX*);
static void CrescentVFX_InitDiagonalH(CrescentVFX*);
static void CrescentVFX_InitDiagonalV(CrescentVFX*);
static void CrescentVFX_InitPlus(CrescentVFX*);
static void CrescentVFX_InitX(CrescentVFX*);
static void CrescentVFX_InitTwinkle(CrescentVFX*);

static void CrescentVFX_Init(CrescentVFX* p) {
  static const CrescentVFXFunc sCrescentVFXInitializers[] = {
      CrescentVFX_InitHorizontal,
      CrescentVFX_InitVertical,
      CrescentVFX_InitDiagonalH,
      CrescentVFX_InitDiagonalV,
      CrescentVFX_InitDiagonalH,
      CrescentVFX_InitDiagonalV,
      CrescentVFX_InitPlus,
      CrescentVFX_InitX,
      CrescentVFX_InitTwinkle,
      CrescentVFX_InitTwinkle,
      CrescentVFX_InitTwinkle,
  };  // 0x0836DB84
  (sCrescentVFXInitializers[p->work[0]])(p);
}

static void CrescentVFX_Stretch(CrescentVFX*);
static void CrescentVFX_Flicker(CrescentVFX*);
static void CrescentVFX_Twinkle(CrescentVFX*);

static void CrescentVFX_Update(CrescentVFX* p) {
  static const CrescentVFXFunc sCrescentVFXUpdates[] = {
      CrescentVFX_Stretch,
      CrescentVFX_Stretch,
      CrescentVFX_Stretch,
      CrescentVFX_Stretch,
      CrescentVFX_Stretch,
      CrescentVFX_Stretch,
      CrescentVFX_Flicker,
      CrescentVFX_Flicker,
      CrescentVFX_Twinkle,
      CrescentVFX_Twinkle,
      CrescentVFX_Twinkle,
  };
  (sCrescentVFXUpdates[p->work[0]])(p);
}

static void CrescentVFX_Delete(CrescentVFX*);
static void CrescentVFX_DieCrossing(CrescentVFX*);

static void CrescentVFX_Die(CrescentVFX* p) {
  static const CrescentVFXFunc sCrescentVFXDeinitializers[] = {
      CrescentVFX_Delete,
      CrescentVFX_Delete,
      CrescentVFX_Delete,
      CrescentVFX_Delete,
      CrescentVFX_DieCrossing,
      CrescentVFX_DieCrossing,
      CrescentVFX_Delete,
      CrescentVFX_Delete,
      CrescentVFX_Delete,
      CrescentVFX_Delete,
      CrescentVFX_Delete,
  };
  (sCrescentVFXDeinitializers[p->work[0]])(p);
}

static void CrescentVFX_InitHorizontal(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->spr.mag.x = Q8(0.5), p->spr.mag.y = Q8(1);
  (p->mag).x = Q8(1), (p->mag).y = Q8(0.5);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_InitVertical(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->spr.mag.x = Q8(1), p->spr.mag.y = Q8(8);
  (p->mag).x = Q8(1), (p->mag).y = Q8(0.5);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_InitDiagonalH(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->spr.mag.x = Q8(0.5), p->spr.mag.y = Q8(1);
  p->angle = 0x20;
  (p->mag).x = Q8(1), (p->mag).y = Q8(0.5);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_InitDiagonalV(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->spr.mag.x = Q8(1), p->spr.mag.y = Q8(0.5);
  p->angle = 0x20;
  (p->mag).x = Q8(1), (p->mag).y = Q8(0.5);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_InitPlus(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->spr.mag.x = Q8(0.5), p->spr.mag.y = Q8(0.5);
  p->work[2] = 0;
  (p->mag).x = Q8(0.5), (p->mag).y = Q8(0.5);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_InitX(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->spr.mag.x = Q8(0.5), p->spr.mag.y = Q8(0.5);
  p->angle = 0x20;
  p->work[2] = 0;
  (p->mag).x = Q8(0.5), (p->mag).y = Q8(0.5);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_InitTwinkle(CrescentVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 14));
  UpdateSpriteAnimation(p);
  p->work[2] = 6;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CrescentVFX_Update(p);
}

static void CrescentVFX_Stretch(CrescentVFX* p) {
  if ((p->work[0] & 1) != 0) {
    p->spr.mag.x = (p->mag).x;
    p->spr.mag.y = (p->mag).y;
  } else {
    p->spr.mag.x = (p->mag).y;
    p->spr.mag.y = (p->mag).x;
  }
  (p->mag).x -= Q8(0.165);
  (p->mag).y += Q8(0.25);
  if ((p->mag).y > Q8(2)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static void CrescentVFX_Flicker(CrescentVFX* p) {
  if ((p->work[2]++ & 1) != 0) {
    p->spr.mag.x = (p->mag).y;
    p->spr.mag.y = (p->mag).x;
  } else {
    p->spr.mag.x = (p->mag).x;
    p->spr.mag.y = (p->mag).y;
  }
  (p->mag).x -= Q8(0.08);
  (p->mag).y += Q8(0.25);
  if ((p->mag).y > Q8(2)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static void CrescentVFX_Twinkle(CrescentVFX* p) {
  static const u8 sTwinkleAngles[4] = {0x00, 0x40, 0x00, 0x00};
  static const u16 sTwinkleScales[3][3] = {
      {Q8(0.375), Q8(0.375), Q8(0.19) },
      {Q8(0.5),   Q8(0.5),   Q8(0.25) },
      {Q8(0.625), Q8(0.625), Q8(0.313)},
  };

  p->work[2]--;
  p->spr.mag.x = sTwinkleScales[p->work[0] - CRESCENT_VFX_TWINKLE_SMALL][p->work[2] >> 1];
  p->spr.mag.y = sTwinkleScales[p->work[0] - CRESCENT_VFX_TWINKLE_SMALL][p->work[2] >> 1];
  p->angle = sTwinkleAngles[p->work[2] >> 1];
  if (p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static void CrescentVFX_Delete(CrescentVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void CrescentVFX_DieCrossing(CrescentVFX* p) {
  if (p->work[0] == CRESCENT_VFX_DIAGONAL_H_CROSSING) {
    CreateCrescentVFX(p->pos.x, p->pos.y, CRESCENT_VFX_DIAGONAL_V);
  } else {
    CreateCrescentVFX(p->pos.x, p->pos.y, CRESCENT_VFX_DIAGONAL_H);
  }
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 残差: x と floorY が callee-saved に残らない (原典は分岐の中で x, floorY を使う何かが reload 後に消えた形), 定数は < 0xEFF でなく 0xF00 を作る比較, Tier A のみ試済
NON_MATCH static void UNUSED FUN_080b4960(s32 x, s32 y, bool8 n) {
#ifdef NONMATCHING_C
  s32 floorY;
  if (n) {
    x += PIXEL(32);
  } else {
    x -= PIXEL(32);
  }
  floorY = Collision_FindFloorY(x, y);
  if (abs(floorY - y) < PIXEL(15)) {
    y = floorY;
  }
#else
  INCFUNC("asm/func/FUN_080b4960.inc");
#endif
}
