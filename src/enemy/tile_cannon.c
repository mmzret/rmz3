#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"

typedef struct TileCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, 属性攻撃を受けたときのエフェクト
  bool8 gunReturned;  // 0xB8, パネル (work[0] != 2) の砲台が引っ込み終わったか
  u8 unk_b9[11];      // 0xB9
} TileCannon;
static_assert(sizeof(TileCannon) == sizeof(Enemy));

typedef void (*TileCannonFunc)(TileCannon*);

bool8 TileCannon_CheckGunDestroyed(TileCannon*);
TileCannon* CreateTileCannonGun(TileCannon*);

void TileCannon_Init(TileCannon* p);
void TileCannon_Update(TileCannon* p);
void TileCannon_Die(TileCannon* p);
static void TileCannon_OnHit(HitboxBody*, Coords32*, Coords32*);

const EnemyRoutine gTileCannonRoutine = {
    [ENTITY_INIT] = (void*)TileCannon_Init,
    [ENTITY_UPDATE] = (void*)TileCannon_Update,
    [ENTITY_DIE] = (void*)TileCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

bool8 TileCannon_CheckGunDestroyed(TileCannon* p) {
  TileCannon* q = (TileCannon*)p->link;
  if (q->mode[0] >= ENTITY_DIE && (q->body).hp == 0) {
    SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 0) | p->work[0]);
    UpdateSpriteAnimation(p);
    p->work[2] = 120;
    p->mode[1] = 1, p->mode[2] = 0;
    return TRUE;
  }
  return FALSE;
}

void TileCannon_WaitElfx(TileCannon* p);
void nop_0807847c(TileCannon* p);

static const TileCannonFunc sTileCannonUpdates1[9] = {
    TileCannon_WaitElfx,
    nop_0807847c,
    nop_0807847c,
    nop_0807847c,
    nop_0807847c,
    nop_0807847c,
    nop_0807847c,
    nop_0807847c,
    nop_0807847c,
};

void TileCannon_Mode0(TileCannon* p);
void TileCannon_Mode1(TileCannon* p);
void TileCannon_Mode2(TileCannon* p);
void TileCannon_Mode3(TileCannon* p);
void TileCannon_Mode4(TileCannon* p);
void TileCannon_Mode5(TileCannon* p);
void TileCannon_Mode6(TileCannon* p);
void TileCannon_Mode7(TileCannon* p);
void TileCannon_Mode8(TileCannon* p);

static const TileCannonFunc sTileCannonUpdates2[9] = {
    TileCannon_Mode0,
    TileCannon_Mode1,
    TileCannon_Mode2,
    TileCannon_Mode3,
    TileCannon_Mode4,
    TileCannon_Mode5,
    TileCannon_Mode6,
    TileCannon_Mode7,
    TileCannon_Mode8,
};

static const HitboxDef sTileCannonHitboxDefs[9] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_GUARD,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     hardness : METAL,
     remaining : 1,
     range : {PIXEL(1), PIXEL(0), PIXEL(10), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(8), PIXEL(0), PIXEL(13), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {-PIXEL(8), PIXEL(0), PIXEL(13), PIXEL(17)},
     },
    {
     kind : HITBOX_GUARD,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : METAL,
     remaining : 1,
     range : {PIXEL(10), PIXEL(0), PIXEL(10), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), PIXEL(0), PIXEL(13), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {-PIXEL(1), PIXEL(0), PIXEL(13), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
};

static const Coords32 sTileCannonElementCoord = {PIXEL(0), PIXEL(0)};

static const u8 sTileCannonInitModes[3] = {1, 1, 4};

static const MotionID sTileCannonMotions[3] = {
    MOTION(OM047_TILE_CANNON, 9),
    MOTION(OM047_TILE_CANNON, 10),
    MOTION(OM047_TILE_CANNON, 11),
};

static const u8 sTileCannonOpenHitboxIdx[6] = {
    0,
    0,
    0,
    1,
    4,
    4,
};

static const u8 sTileCannonCloseHitboxIdx[6] = {
    4,
    4,
    1,
    0,
    0,
    0,
};

// パネルから出てくる砲台を作る
TileCannon* CreateTileCannonGun(TileCannon* panel) {
  TileCannon* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_TILE_CANNON);
    p->work[0] = 2;
    p->pos.x = panel->pos.x;
    p->pos.y = panel->pos.y;
    p->owner = (Entity*)panel;
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = panel->uniqueID;
  }
  return p;
}

static void TileCannon_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されていれば Die を呼んで TRUE を返す
bool8 TileCannon_CheckDeath(TileCannon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    TileCannon_Die(p);
    return TRUE;
  }
  return FALSE;
}

// パネルが凍った最初のフレームだけモードを進め, 凍っている間は TRUE を返して止める
bool8 TileCannon_UpdateFrozen(TileCannon* p) {
  switch (p->mode[3]) {
    case 0: {
      if (IsFrozen(p)) {
        (sTileCannonUpdates1[p->mode[1]])(p);
        (sTileCannonUpdates2[p->mode[1]])(p);
        p->mode[3]++;
        UpdateSpriteAnimation(p);
        return TRUE;
      }
      break;
    }
    case 1: {
      if (p->mode[1] == 3) TileCannon_CheckGunDestroyed(p);
      if (IsFrozen(p)) return TRUE;
      p->mode[3] = 0;
      break;
    }
  }
  return FALSE;
}

// 属性攻撃を受けたらエフェクトを付けてモード 0 へ
void TileCannon_ApplyElementHit(TileCannon* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sTileCannonElementCoord);
    if (p->elfx != NULL) {
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// 種類 (work[0]) ごとの当たり判定を付け, 砲台 (work[0] == 2) は改造カードで HP を増やして最初の更新をする
void TileCannon_Init(TileCannon* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sTileCannonInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] != 2) {
    INIT_BODY(p, &sTileCannonHitboxDefs[0], 1, NULL);
    p->pos.x += PIXEL(8);
    p->pos.y += PIXEL(9);
  } else {
    if (FLAG(gSystemSaveData.flags, MOD_TILE_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, &sTileCannonHitboxDefs[7], 10, NULL);
    } else {
      INIT_BODY(p, &sTileCannonHitboxDefs[7], 6, NULL);
    }
  }
  HitboxBody_SetOnHit(TileCannon_OnHit, &p->body);
  p->elfx = NULL;
  p->work[2] = 40;
  p->renderPrio = 31;
  TileCannon_Update(p);
}

// 砲台はパネルが消えたら消え, 属性攻撃と倒されたかを見て, パネルは凍結を見てから今のモードの処理をする
void TileCannon_Update(TileCannon* p) {
  if (p->work[0] == 2) {
    if ((p->owner)->mode[0] > ENTITY_UPDATE) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    TileCannon_ApplyElementHit(p);
    if (TileCannon_CheckDeath(p)) return;
  } else {
    if (TileCannon_UpdateFrozen(p)) return;
  }
  (sTileCannonUpdates1[p->mode[1]])(p);
  (sTileCannonUpdates2[p->mode[1]])(p);
}

// 砲台が倒されたとき, 煙と破片を出してスコアとディスクの判定をして消える
void TileCannon_Die(TileCannon* p) {
  Coords32 c;
  c.x = p->pos.x;
  c.y = p->pos.y;
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sTileCannonMotions, 3);
  TryDropItem(0, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

void nop_0807847c(TileCannon* p) {}

// 属性攻撃のエフェクトが消えたら当たり判定を戻してモード 7 へ
void TileCannon_WaitElfx(TileCannon* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sTileCannonHitboxDefs[7]);
    p->elfx = NULL;
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

void TileCannon_Mode0(TileCannon* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sTileCannonHitboxDefs[8]);
    p->mode[2]++;
  }
}

// パネルを閉じた姿で 40 フレーム待ってから開くモードへ
void TileCannon_Mode1(TileCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sTileCannonHitboxDefs[0]);
      p->gunReturned = FALSE;
      SET_FACING(p, FALSE);
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 0) | p->work[0]);
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// パネルが開くアニメのコマごとに当たり判定を変え, 開ききったら砲台を出すモードへ
void TileCannon_Mode2(TileCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 0) | p->work[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sTileCannonHitboxDefs[sTileCannonOpenHitboxIdx[(p->motion).cmdIdx]]);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 砲台を出して, 砲台が壊されるか引っ込むのを待ち, 引っ込んだら閉じるモードへ
void TileCannon_Mode3(TileCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sTileCannonHitboxDefs[0]);
      p->link = (Entity*)CreateTileCannonGun(p);
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 4) + p->work[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!TileCannon_CheckGunDestroyed(p) && p->gunReturned) {
        p->mode[1] = 8, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 開くアニメが終わったらモード 5 へ
void TileCannon_Mode4(TileCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 砲台, 120 フレームの間ゼロの方へ少しずつ向きを変え, 撃つモードへ
// 保留: 命令数は一致, p と panel のレジスタが r5 / r6 で入れ替わるだけ (原典は p が r5)
// len は和を 2 文で積み Sqrt(len) << 8 にすると 2 乗の和の形は合う, 変数を関数の先頭に置く, y を変数にしない, dx / dy を Coords32 で受ける (18 命令増える) のは試済
NON_MATCH void TileCannon_Mode5(TileCannon* p) {
#ifdef NONMATCHING_C
  TileCannon* panel = (TileCannon*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 6));
      p->angle = 0;
      p->work[2] = 120;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = Q8(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!IsFrozen(panel)) {
        s32 dx, dy, y, len;
        dx = pZero2->pos.x - p->pos.x;
        y = p->pos.y + PIXEL(24);
        dy = pZero2->pos.y - y;
        len = (dx >> 8) * (dx >> 8);
        len += (dy >> 8) * (dy >> 8);
        len = Sqrt(len) << 8;
        dx = (dx * PIXEL(1)) / len;
        dy = (dy * PIXEL(1)) / len;
        VELOCITY(p)->x += (dx - VELOCITY(p)->x) / 8;
        VELOCITY(p)->y += (dy - VELOCITY(p)->y) / 8;
        p->angle = (ArcTan2(VELOCITY(p)->x, VELOCITY(p)->y) >> 8) - 64;
        if (--p->work[2] == 0) {
          p->mode[1] = 6, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/TileCannon_Mode5.inc");
#endif
}

// 向いている方へレモン弾を 2 発撃ち, 撃ち終わったら引っ込むモードへ
void TileCannon_Mode6(TileCannon* p) {
  TileCannon* panel = (TileCannon*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 c;
      u8 angle = p->angle;
      // FAKEMATCH(staged-store)
      c.x = p->pos.x;
      c.x += COS(angle + 64) * 14;
      c.y = p->pos.y;
      c.y += SIN(angle + 64) * 14;
      CreateLemon(&c, PIXEL(2), angle - 64);
      PlaySound(SE_ENEMY_SHOT);
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 3: {
      p->work[3] = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      if (!IsFrozen(panel) && --p->work[3] == 0) {
        p->work[2]--;
        if (p->work[2] == 0) {
          p->mode[1] = 7, p->mode[2] = 0;
        } else {
          p->mode[2] = 1;
        }
      }
      break;
    }
  }
}

// 砲台の向きを真下へ戻しながら引っ込み, 戻りきったらパネルに知らせて消える
void TileCannon_Mode7(TileCannon* p) {
  TileCannon* panel = (TileCannon*)p->owner;
  if (p->mode[2] == 0 && !IsFrozen(panel)) {
    VELOCITY(p)->x += -VELOCITY(p)->x / 8;
    VELOCITY(p)->y += (Q8(1) - VELOCITY(p)->y) / 8;
    if (VELOCITY(p)->y > 240) {
      SetSpriteAnimation(panel, MOTION(OM047_TILE_CANNON, 2) + panel->work[0]);
      UpdateSpriteAnimation(panel);
      panel->gunReturned = TRUE;
      panel->link = NULL;
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    } else {
      p->angle = (ArcTan2(VELOCITY(p)->x, VELOCITY(p)->y) >> 8) - 64;
    }
  }
}

// パネルが閉じるアニメのコマごとに当たり判定を変え, 閉じきったら 60 フレーム待つモードへ
void TileCannon_Mode8(TileCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, TRUE);
      SetSpriteAnimation(p, MOTION(OM047_TILE_CANNON, 2) + p->work[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sTileCannonHitboxDefs[sTileCannonCloseHitboxIdx[(p->motion).cmdIdx]]);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 1, p->mode[2] = 0;
        p->work[2] = 60;
      }
      break;
    }
  }
}
