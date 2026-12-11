#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "solid.h"
#include "sound.h"
#include "stage/anatre_forest.h"
#include "stage/old_residential.h"
#include "stagerun.h"
#include "vfx.h"

/*
  旧居住区, アナトレーの森で、フレイムチップで木や蔦を燃やした際の炎のエフェクト(延焼処理に当たり判定を使うので Solid を使っているっぽい)
  ただし、Solid のスロットに余裕がないときは VFX29 を代わりに生成
*/

static void Solid3_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

static void Solid3_Init(Solid* p);
static void Solid3_Update(Solid* p);
static void Solid3_Die(Solid* _);

const SolidRoutine gBurningFlameRoutine = {
    [ENTITY_INIT] = (void*)Solid3_Init,
    [ENTITY_UPDATE] = (void*)Solid3_Update,
    [ENTITY_DIE] = (void*)Solid3_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};  // 0x0836FDC0

// id: FALSE = 旧居住区, TRUE = アナトレーの森
// 作った時点では燃えてない、不可視の判定だけがあり、 Solid3_OnHit で　着火を行う
Solid* CreateLeafBurn(u8 id) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_BURNING_FLAME);
    p->work[0] = id, p->work[1] = 0;
  }
  return p;
}

void FUN_080cb3b8(Entity* e, s32 x, s32 y) {
  Entity* p = NULL;
  // Solid のスロットに余裕があるなら Solid で作るが、そうでないなら VFX で作る
  if (gSolidHeaderPtr->remaining >= 8) {
    p = AllocEntityLast(gSolidHeaderPtr);
    if (p != NULL) {
      INIT_SOLID_ROUTINE(p, SOLID_BURNING_FLAME);
      p->pos.x = (x & ~(PIXEL(16) - 1)) + PIXEL(8);
      p->pos.y = (y & ~(PIXEL(16) - 1)) + PIXEL(16);
      p->work[0] = e->work[0];
      if (e->work[1] < 0xFF) {
        p->work[1] = e->work[1] + 1;  // 延焼の連鎖数
      } else {
        p->work[1] = e->work[1];
      }
    }
  }
  if (p == NULL) {
    // 妥協召喚
    p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_BURNING_FLAME_FX);
      p->pos.x = (x & ~(PIXEL(16) - 1)) + PIXEL(8);
      p->pos.y = (y & ~(PIXEL(16) - 1)) + PIXEL(16);
      p->work[0] = e->work[0];
      if (e->work[1] < 0xFF) {
        p->work[1] = e->work[1] + 1;  // 延焼の連鎖数
      } else {
        p->work[1] = e->work[1];
      }
    }
  }
  if (p != NULL) {
    if (e->work[0] == 0) {
      OldResidential_ClearTile(x, y);  // 旧居住区
    } else {
      AnatreForest_ClearTile(x, y);  // アナトレーの森
    }
  }
}

void FUN_080cb4c0(Solid* p) {
  s32 y, y2;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM032_BURNING_FIRE, 0));
  (p->spr).oam.priority = 0;
  if (p->work[0] == 0) {
    y = p->pos.y;  // 旧居住区
  } else {
    y = p->pos.y - PIXEL(480);  // アナトレーの森
  }
  y >>= 12;
  y2 = y;
  if (y < 0) {
    y += 31;
  }
  p->renderPrio = 31 - (y2 - (y >> 5) * 32);
  p->work[2] = (p->work[1] & 3) + 5;  // lifetime
}

// 0x080CB528
// アチアチ
s16 FUN_080cb528(Solid* p) {
  s32 x, y;
  u8 count = 0;
  u8 ldru = 0;  // 延焼方向 (左, 下, 右, 上)
  UpdateSpriteAnimation(p);
  if (p->work[2] != 0) {
    p->work[2]--;
    return TRUE;
  }
  x = p->pos.x;
  y = p->pos.y - PIXEL(8);
  if (p->work[0] == 0) {
    // 旧居住区
    if (OldResidential_GetTileAt(x, y - PIXEL(16))) {
      count++;
      ldru |= (1 << 0);
    }
    if (OldResidential_GetTileAt(x + PIXEL(16), y)) {
      count++;
      ldru |= (1 << 1);
    }
    if (OldResidential_GetTileAt(x, y + PIXEL(16))) {
      count++;
      ldru |= (1 << 2);
    }
    if (OldResidential_GetTileAt(x - PIXEL(16), y)) {
      count++;
      ldru |= (1 << 3);
    }
  } else {
    // アナトレーの森
    if (AnatreForest_GetTileAt(x, y - PIXEL(16))) {
      count++;
      ldru |= (1 << 0);
    }
    if (AnatreForest_GetTileAt(x + PIXEL(16), y)) {
      count++;
      ldru |= (1 << 1);
    }
    if (AnatreForest_GetTileAt(x, y + PIXEL(16))) {
      count++;
      ldru |= (1 << 2);
    }
    if (AnatreForest_GetTileAt(x - PIXEL(16), y)) {
      count++;
      ldru |= (1 << 3);
    }
  }
  if (count == 0) {
    return FALSE;
  }
  if (gSolidHeaderPtr->remaining + gVFXHeaderPtr->remaining < ((s32)count - 1)) {
    return TRUE;
  }

  if (ldru & (1 << 0)) {
    p->pos.y -= PIXEL(16);
    ldru ^= (1 << 0);
  } else if (ldru & (1 << 1)) {
    p->pos.x += PIXEL(16);
    ldru ^= (1 << 1);
  } else if (ldru & (1 << 2)) {
    p->pos.y += PIXEL(16);
    ldru ^= (1 << 2);
  } else if (ldru & (1 << 3)) {
    p->pos.x -= PIXEL(16);
    ldru ^= (1 << 3);
  }

  if (p->work[0] == 0) {
    OldResidential_ClearTile(p->pos.x, p->pos.y - PIXEL(8));  // 旧居住区
  } else {
    AnatreForest_ClearTile(p->pos.x, p->pos.y - PIXEL(8));  // アナトレーの森
  }
  if (ldru & (1 << 0)) FUN_080cb3b8((Entity*)p, x, y - PIXEL(16));
  if (ldru & (1 << 1)) FUN_080cb3b8((Entity*)p, x + PIXEL(16), y);
  if (ldru & (1 << 2)) FUN_080cb3b8((Entity*)p, x, y + PIXEL(16));
  if (ldru & (1 << 3)) FUN_080cb3b8((Entity*)p, x - PIXEL(16), y);
  FUN_080cb4c0(p);
  return TRUE;
}

static const HitboxDef sSolid3HitboxDef;

void Solid3_Init(Solid* p) {
  p->flags |= FLIPABLE;
  if (p->work[1] == 0) {
    INIT_BODY(p, &sSolid3HitboxDef, 0, Solid3_OnHit);
    p->flags2 &= ~WHITE_PAINTABLE;
    p->invincibleID = p->uniqueID;
  } else {
    FUN_080cb4c0(p);
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid3_Update(p);
}

static void Solid3_Update(Solid* p) {
  if (p->work[1] == 0) {  // 最初の炎
    Camera* cam = CAM;
    p->pos.x = cam->pos.x;
    p->pos.y = cam->pos.y;
    if (p->mode[1] != 0) {
      s32 x1 = UNK_COORD(p)->x;
      s32 y1 = UNK_COORD(p)->y;
      s32 x2 = VELOCITY(p)->x;
      s32 y2 = VELOCITY(p)->y;
      if (p->work[0] == 0) {
        // 旧居住区
        if (OldResidential_GetTileAt(x1, y1)) FUN_080cb3b8((Entity*)p, x1, y1);
        if (OldResidential_GetTileAt(x1 + x2, y1 + y2)) FUN_080cb3b8((Entity*)p, x1 + x2, y1 + y2);
        if (OldResidential_GetTileAt(x1 + x2, y1 - y2)) FUN_080cb3b8((Entity*)p, x1 + x2, y1 - y2);
        if (OldResidential_GetTileAt(x1 - x2, y1 + y2)) FUN_080cb3b8((Entity*)p, x1 - x2, y1 + y2);
        if (OldResidential_GetTileAt(x1 - x2, y1 - y2)) FUN_080cb3b8((Entity*)p, x1 - x2, y1 - y2);
      } else {
        // アナトレーの森
        if (AnatreForest_GetTileAt(x1, y1)) FUN_080cb3b8((Entity*)p, x1, y1);
        if (AnatreForest_GetTileAt(x1 + x2, y1 + y2)) FUN_080cb3b8((Entity*)p, x1 + x2, y1 + y2);
        if (AnatreForest_GetTileAt(x1 + x2, y1 - y2)) FUN_080cb3b8((Entity*)p, x1 + x2, y1 - y2);
        if (AnatreForest_GetTileAt(x1 - x2, y1 + y2)) FUN_080cb3b8((Entity*)p, x1 - x2, y1 + y2);
        if (AnatreForest_GetTileAt(x1 - x2, y1 - y2)) FUN_080cb3b8((Entity*)p, x1 - x2, y1 - y2);
      }
      p->mode[1] = 0;
    }
  } else {
    if (!FUN_080cb528(p)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  }
}

static void Solid3_Die(Solid* _) {}

// 0x080CB980
static void Solid3_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* p = body->owner;
  if (p->mode[1] == 0) {
    s32 x, y;
    s32 dx, dy;
    const HitboxDef* collisions = (body->opponent)->hitDef;
    Coords32* c = (body->opponent)->coord;
    const Rect* range = &collisions->range;
    if ((((body->opponent)->owner)->flags & X_FLIP) == 0) {
      x = c->x + range->x;
    } else {
      x = c->x - range->x;
    }
    y = c->y + range->y;
    dx = (u16)range->w >> 1;
    dy = (u16)range->h >> 1;
    if (p->work[0] == 0) {
      // 旧居住区
      if (OldResidential_GetTileAt(x, y) || OldResidential_GetTileAt(x + dx, y + dy) || OldResidential_GetTileAt(x + dx, y - dy) || OldResidential_GetTileAt(x - dx, y + dy) || OldResidential_GetTileAt(x - dx, y - dy)) {
        UNK_COORD(p)->x = x, UNK_COORD(p)->y = y;
        VELOCITY(p)->x = dx, VELOCITY(p)->y = dy;
        if (!isSoundPlaying(SE_FLAME)) PlaySound(SE_FLAME);
        p->mode[1] = 1;
      }
    } else {
      // アナトレーの森
      if (AnatreForest_GetTileAt(x, y) || AnatreForest_GetTileAt(x + dx, y + dy) || AnatreForest_GetTileAt(x + dx, y - dy) || AnatreForest_GetTileAt(x - dx, y + dy) || AnatreForest_GetTileAt(x - dx, y - dy)) {
        UNK_COORD(p)->x = x, UNK_COORD(p)->y = y;
        VELOCITY(p)->x = dx, VELOCITY(p)->y = dy;
        if (!isSoundPlaying(SE_FLAME)) PlaySound(SE_FLAME);
        p->mode[1] = 1;
      }
    }
    (body->status) &= ~BODY_STATUS_WHITE;
  }
}

static const HitboxDef sSolid3HitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  damage : 0,
  attr : {hurtMask : 0x442108},
  hitzone : 0xFF,
  remaining : 0,
  range : {PIXEL(0), PIXEL(0), -PIXEL(1), -PIXEL(1)},
};  // 0x0836FDD4
