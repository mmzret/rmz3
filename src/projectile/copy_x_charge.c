#include "boss/copy_x.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "palette.h"
#include "projectile.h"
#include "stagerun.h"
#include "tile.h"
#include "window.h"

// コピーXのチャージショット + レイジングエクスチャージ(ﾓｳﾕﾙｻﾝ!)
// 0x34 (spr) は種類で使い方が違う, ショットとオーラは Sprite, レイジングエクスチャージと Kind3 は USE_COMMON_OAM_RENDERER を落として描画タスク (RenderData) として使う
// 同じ型に両方があるので ENTITY_RENDER_TASK にはしていない (保留)
typedef struct CopyXCharge {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  Coords32 origin;  // 0xB4, 動きの基準点, チャージショットでは回る中心
  u8 unk_bc[8];     // 0xBC
} CopyXCharge;
static_assert(sizeof(CopyXCharge) == sizeof(Projectile));

typedef void (*CopyXChargeFunc)(CopyXCharge*);

// Entity.work[0]
enum {
  CHARGE_SHOT = 0,
  CHARGE_AURA = 1,
  RAGING_EX_CHARGE = 2,  // レイジングエクスチャージ(ﾓｳﾕﾙｻﾝ!)
  KIND3_UNUSED = 3,      // 使われてなさそう, 2のレイジングエクスチャージと似たような処理っぽい
};

void CreateCopyXElecIceShotChild(Entity* e, u8 param_2, u8 param_3);

static void CopyXCharge_Init(CopyXCharge* p);
static void CopyXCharge_Update(CopyXCharge* p);
static void CopyXCharge_Die(CopyXCharge* p);

const ProjectileRoutine gCopyXChargeRoutine = {
    [ENTITY_INIT] = (void*)CopyXCharge_Init,
    [ENTITY_UPDATE] = (void*)CopyXCharge_Update,
    [ENTITY_DIE] = (void*)CopyXCharge_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080A9AA0
void CreateCopyXCharge(Entity* e, u8 kind, u8 unusedval) {
  CopyXCharge* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_28);
    p->work[0] = kind, p->work[1] = unusedval;
    p->owner = (void*)e;
    p->pos = e->pos;
  }
}

static void CopyXCharge_InitShot(CopyXCharge* p);
static void CopyXCharge_InitAura(CopyXCharge* p);
static void CopyXCharge_InitRagingEXCharge(CopyXCharge* p);
static void CopyXCharge_InitKind3(CopyXCharge* p);

static void CopyXCharge_Init(CopyXCharge* p) {
  static const CopyXChargeFunc sCopyXChargeInits[4] = {
      CopyXCharge_InitShot,
      CopyXCharge_InitAura,
      CopyXCharge_InitRagingEXCharge,
      CopyXCharge_InitKind3,
  };  // 0x0836C20C
  (sCopyXChargeInits[p->work[0]])(p);
}

static void CopyXCharge_UpdateShot(CopyXCharge* p);
static void CopyXCharge_UpdateAura(CopyXCharge* p);
static void CopyXCharge_UpdateRagingEXCharge(CopyXCharge* p);
static void CopyXCharge_UpdateKind3(CopyXCharge* p);

static void CopyXCharge_Update(CopyXCharge* p) {
  static const CopyXChargeFunc sCopyXChargeUpdates[4] = {
      CopyXCharge_UpdateShot,
      CopyXCharge_UpdateAura,
      CopyXCharge_UpdateRagingEXCharge,
      CopyXCharge_UpdateKind3,
  };  // 0x0836C21C
  (sCopyXChargeUpdates[p->work[0]])(p);
}

static void CopyXCharge_Die(CopyXCharge* p) {
  if (p->work[0] >= RAGING_EX_CHARGE) {
    gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[2] |= 0xFE;
    gPaletteManager.buf[0] = RGB_BLACK;
  }
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static const HitboxDef sCopyXChargeHitboxDefs[];

static void CopyXCharge_InitShot(CopyXCharge* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM095_COPYX_CHARGE, 0));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(31);
    VELOCITY(p)->x = PIXEL(1) / 2;
    p->work[2] = 0x7F;
  } else {
    p->pos.x -= PIXEL(31);
    VELOCITY(p)->x = -PIXEL(1) / 2;
    p->work[2] = 0x0;
  }
  p->pos.y -= PIXEL(24);
  VELOCITY(p)->y = 0;
  p->work[3] = 0;
  INIT_BODY(p, &sCopyXChargeHitboxDefs[0], 64, NULL);
  (p->origin).x = p->pos.x, (p->origin).y = p->pos.y;
  p->mode[2] = 1;
  CopyXCharge_Update(p);
}

static void CopyXCharge_UpdateShot(CopyXCharge* p) {
  UpdateSpriteAnimation(p);
  if (p->flags & X_FLIP) {
    p->pos.x = (p->origin).x + COS(p->work[2]) * 11;
    p->pos.y = (p->origin).y + SIN(p->work[2]) * 22;
    p->work[2] += 16;
    VELOCITY(p)->x += 8;
    if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
  } else {
    p->pos.x = (p->origin).x + COS(p->work[2]) * 11;
    p->pos.y = (p->origin).y + SIN(p->work[2]) * 22;
    p->work[2] -= 16;
    VELOCITY(p)->x -= 8;
    if (VELOCITY(p)->x < -PIXEL(2)) VELOCITY(p)->x = -PIXEL(2);
  }
  if (((p->work[3]++) & 3) == 0) CreateCopyXElecIceShotChild((void*)p, 6, 0);
  (p->origin).x += VELOCITY(p)->x;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void CopyXCharge_InitAura(CopyXCharge* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  (p->flags) |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM095_COPYX_CHARGE, 1));
  p->mode[2] = 1;
  CopyXCharge_Update(p);
}

static void CopyXCharge_UpdateAura(CopyXCharge* p) {
  BossCopyX* q = (BossCopyX*)(p->owner);
  p->pos = q->pos;
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (q->charged) {
    if (p->mode[2] != 0) SetSpriteAnimation(p, MOTION(OM095_COPYX_CHARGE, 1));
    p->flags |= DISPLAY;
    p->mode[2] = 0;
  } else {
    p->flags &= ~DISPLAY;
    p->mode[2] = 1;
  }
  UpdateSpriteAnimation(p);
  if (q->mode[0] >= ENTITY_DIE) SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
}

static void CopyXCharge_DrawRagingEXCharge(void* t, Viewport* vp);
static void CopyXCharge_DrawKind3(void* t, Viewport* vp);

// 0x080A9E74
static void CopyXCharge_InitRagingEXCharge(CopyXCharge* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  SetTaskCallback((void*)&p->spr, CopyXCharge_DrawRagingEXCharge);
  (p->spr).sprites = (void*)p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->pos = q->pos;
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = WININ_WIN0_CLR | WININ_WIN0_OBJ | WININ_WIN0_BG0;
  gWindowRegBuffer.winin[2] |= WINOUT_WIN01_BG3 | WINOUT_WIN01_BG2 | WINOUT_WIN01_BG1;
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;  // NOTE: gPaletteManager.buf[0] = RGB_WHITE; だとコンパイル結果が一致しなかった
  p->work[2] = p->work[3] = 0;
  CopyXCharge_Update(p);
}

// レイジングエクスチャージの光が広がって 120 フレーム当たり判定を出し, 縮んで消える
static void CopyXCharge_UpdateRagingEXCharge(CopyXCharge* p) {
  if (gStageRun.missionStatus & MISSION_PLAYER_DEAD) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    CopyXCharge_Die(p);
    return;
  }
  switch (p->mode[1]) {
    case 0: {
      p->work[3] += 4;
      if (p->work[3] >= 32) {
        p->mode[1]++;
        p->work[2] = 120;
        INIT_BODY(p, &sCopyXChargeHitboxDefs[2], 1, NULL);
      }
      break;
    }
    case 1: {
      if (--p->work[2] == 0xFF) {
        p->mode[1]++;
        EXIT_BODY(p);
      }
      break;
    }
    case 2: {
      p->work[3] -= 4;
      if (p->work[3] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        CopyXCharge_Die(p);
      }
      break;
    }
  }
  p->mode[3]++;
}

// レイジングエクスチャージの光の幅に合わせて窓 (WIN1) の範囲を決め, 背景色を白と青で点滅させる
static void CopyXCharge_DrawRagingEXCharge(void* t, Viewport* vp) {
  PixelCoords* lt = &vp->topLeft;
  CopyXCharge* p = (CopyXCharge*)((Sprite*)t)->sprites;
  if (p->mode[0] <= ENTITY_UPDATE) {
    s32 x = (p->pos.x - lt->x) >> 8;
    s32 bottom = ((p->pos.y - lt->y) >> 8) + 2;
    s16 left, right;
    if ((p->mode[3] & 3) > 1) {
      (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
    } else {
      (*(u16*)(&gPaletteManager.buf[0])) = RGB(0, 0, 31);
    }
    left = x - p->work[3];
    right = x + p->work[3];
    if (left < 0) {
      left = 0;
    } else if (left > DISPLAY_WIDTH) {
      left = DISPLAY_WIDTH;
    }
    if (right < 0) {
      right = 0;
    } else if (right > DISPLAY_WIDTH) {
      right = DISPLAY_WIDTH;
    }
    if (bottom < 0) {
      bottom = 0;
    } else if (bottom > DISPLAY_HEIGHT) {
      bottom = DISPLAY_HEIGHT;
    }
    gWindowRegBuffer.winH.half[1] = WIN_RANGE2(left, right & 0xFF);
    gWindowRegBuffer.winV.half[1] = bottom & 0xFF;
  }
}

static void CopyXCharge_InitKind3(CopyXCharge* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  SetTaskCallback((void*)&p->spr, CopyXCharge_DrawKind3);
  (p->spr).sprites = (void*)p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->pos = q->pos;
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = WININ_WIN0_CLR | WININ_WIN0_OBJ | WININ_WIN0_BG0;
  gWindowRegBuffer.winin[2] |= WINOUT_WIN01_BG3 | WINOUT_WIN01_BG2 | WINOUT_WIN01_BG1;
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
  (p->origin).x = p->pos.x, (p->origin).y = p->pos.y;
  p->work[2] = p->work[3] = 0;
  CopyXCharge_Update(p);
}

static void CopyXCharge_UpdateKind3(CopyXCharge* p) {
  Entity* q = p->owner;
  p->pos = q->pos;
  p->work[3]++;
  if (q->mode[1] != 15) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    CopyXCharge_Die(p);
  }
}

// 基準点から自分の位置までの横長の帯を窓 (WIN1) で切り抜き, 背景色を白と黄で点滅させる
static void CopyXCharge_DrawKind3(void* t, Viewport* vp) {
  PixelCoords* lt = &vp->topLeft;
  CopyXCharge* p = (CopyXCharge*)((Sprite*)t)->sprites;
  if (p->mode[0] <= ENTITY_UPDATE) {
    s32 x = (p->pos.x - lt->x) >> 8;
    s32 y = (((p->origin).y - lt->y) >> 8) - 32;
    s16 left, right, top, bottom;
    if ((p->work[3] & 3) > 1) {
      (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
    } else {
      (*(u16*)(&gPaletteManager.buf[0])) = RGB(31, 31, 0);
    }
    left = ((p->origin).x - lt->x) >> 8;
    right = x;
    if (left > right) {
      s16 tmp = left;
      left = right;
      right = tmp;
    }
    if (left < 0) {
      left = 0;
    } else if (left > DISPLAY_WIDTH) {
      left = DISPLAY_WIDTH;
    }
    if (right < 0) {
      right = 0;
    } else if (right > DISPLAY_WIDTH) {
      right = DISPLAY_WIDTH;
    }
    top = y - 8;
    bottom = y + 8;
    if (top < 0) {
      top = 0;
    } else if (top > DISPLAY_HEIGHT) {
      top = DISPLAY_HEIGHT;
    }
    if (bottom < 0) {
      bottom = 0;
    } else if (bottom > DISPLAY_HEIGHT) {
      bottom = DISPLAY_HEIGHT;
    }
    gWindowRegBuffer.winH.half[1] = WIN_RANGE2(left, right & 0xFF);
    gWindowRegBuffer.winV.half[1] = WIN_RANGE2(top, bottom & 0xFF);
  }
}

static const HitboxDef sCopyXChargeHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 1,
     hardness : METAL,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(127), PIXEL(64), -PIXEL(1)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(127), PIXEL(64), -PIXEL(1)},
     },
};  // 0x0836C22C
