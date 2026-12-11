#include "boss.h"
#include "element.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "vfx.h"
#include "vfx/battle.h"

// ボス死亡時の爆発, 爆発時には、火球や漏れ出る光、誘爆のエフェクトなどがあるが、すべてのエフェクトをここで担う
typedef struct BossExplosion {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 unk_74[12];  // 0x74
  u16 timer;      // 0x80, 光や誘爆を出し続ける残りフレーム数
  u8 unk_82[2];   // 0x82
} BossExplosion;
static_assert(sizeof(BossExplosion) == sizeof(VFX));

typedef void (*BossExplosionFunc)(BossExplosion*);

// Entity.work[0]
enum {
  BOSS_EXPLOSION_MAIN = 0,      // 全体の進行役, ボスを点滅させ, 下の 3 つを出し続ける (CreateBossExplosion)
  BOSS_EXPLOSION_LIGHT = 1,     // 漏れ出る光の筋 (OM238_BOSS_EXPLOSION_LIGHT), work[1] が向き (4 方向)
  BOSS_EXPLOSION_MODE_2 = 2,    // 誘爆エフェクト？, work[1] の向きへ飛ぶ
  BOSS_EXPLOSION_FIREBALL = 3,  // 火球
};

static void BossExplosion_Init(BossExplosion*);
static void BossExplosion_Update(BossExplosion*);
static void BossExplosion_Die(BossExplosion*);

const VFXRoutine gBossExplosionRoutine = {
    [ENTITY_INIT] = (void*)BossExplosion_Init,
    [ENTITY_UPDATE] = (void*)BossExplosion_Update,
    [ENTITY_DIE] = (void*)BossExplosion_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateBossExplosion(Entity* boss, Coords32* c) {
  BossExplosion* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BOSS_EXPLOSION);
    p->owner = (void*)boss;
    (*VELOCITY(p)) = *c;
    p->work[0] = 0, p->work[1] = 0;
  }
  return (Entity*)p;
}

static void BossExplosion_CreatePart(Entity* e, Coords32* c, u8 kind, u8 dir) {
  BossExplosion* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BOSS_EXPLOSION);
    p->owner = (void*)e;
    p->pos = *c;
    p->work[0] = kind, p->work[1] = dir;
  }
}

static void BossExplosion_InitMain(BossExplosion*);
static void BossExplosion_InitLight(BossExplosion*);
static void BossExplosion_InitMode2(BossExplosion*);
static void BossExplosion_InitFireball(BossExplosion*);

static void BossExplosion_Init(BossExplosion* p) {
  static const BossExplosionFunc sBossExplosionInitializers[4] = {
      BossExplosion_InitMain,
      BossExplosion_InitLight,
      BossExplosion_InitMode2,
      BossExplosion_InitFireball,
  };  // 0x0836F940
  (sBossExplosionInitializers[p->work[0]])(p);
}

static void BossExplosion_UpdateMain(BossExplosion*);
static void BossExplosion_UpdateLight(BossExplosion*);
static void BossExplosion_UpdateMode2(BossExplosion*);
static void BossExplosion_UpdateFireball(BossExplosion*);

static void BossExplosion_Update(BossExplosion* p) {
  static const BossExplosionFunc sBossExplosionUpdates[4] = {
      BossExplosion_UpdateMain,
      BossExplosion_UpdateLight,
      BossExplosion_UpdateMode2,
      BossExplosion_UpdateFireball,
  };  // 0x0836F950
  (sBossExplosionUpdates[p->work[0]])(p);
}

static void BossExplosion_DeinitMain(BossExplosion*);
static void BossExplosion_DeinitLight(BossExplosion*);
static void BossExplosion_DeinitMode2(BossExplosion*);
static void BossExplosion_DeinitFireball(BossExplosion*);

static void BossExplosion_Die(BossExplosion* p) {
  static const BossExplosionFunc sBossExplosionDeinitializers[4] = {
      BossExplosion_DeinitMain,
      BossExplosion_DeinitLight,
      BossExplosion_DeinitMode2,
      BossExplosion_DeinitFireball,
  };  // 0x0836F960
  (sBossExplosionDeinitializers[p->work[0]])(p);
}

static void BossExplosion_InitMain(BossExplosion* p) {
  Entity* boss = p->owner;
  p->work[2] = 16;
  p->work[3] = 0;
  p->work[1] = 0;
  gElFxManager.delay = 4;
  p->pos = boss->pos;
  if (boss->flags & X_FLIP) {
    p->pos.x -= VELOCITY(p)->x;
  } else {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  BossExplosion_Update(p);
}

// 向きと大きさを乱数で決めた光の筋を出す, 向きは work[1] の 4 方向のどれかに乱数を足したもの
// 残差は SET_FACING の後で定数 1 を sb に入れる一時レジスタが r0 (原典は r4) で, そのため 256 を 0x7F + 0x81 で作る 1 命令 (命令数 132 対 133)
// Tier A-C は試済 (足し算の順, mag の型, 宣言の順, % 2), 未: SET_FACING を展開した書き方
NON_MATCH static void BossExplosion_InitLight(BossExplosion* p) {
#ifdef NONMATCHING_C
  u32 mag;
  u8 angle;
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM238_BOSS_EXPLOSION_LIGHT, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, RANDOM(gRng) & 1);
  (p->spr).oam.priority = 0;
  mag = Q8(1) + (RANDOM(gRng) & 0x7F);
  angle = p->work[1] * 64 + (RANDOM(gRng) & 0x3F);
  (p->spr).mag.x = mag;
  (p->spr).mag.y = mag >> 1;
  p->angle = angle;
  p->work[2] = RANDOM(gRng) % 20;
  p->work[3] = angle;
  UNK_COORD(p)->x = 128;
  UNK_COORD(p)->y = 16;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  BossExplosion_Update(p);
#else
  INCFUNC("asm/func/BossExplosion_InitLight.inc");
#endif
}

static void BossExplosion_InitMode2(BossExplosion* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 1));
  UpdateSpriteAnimation(p);
  VELOCITY(p)->x = COS(p->work[1]), VELOCITY(p)->y = SIN(p->work[1]);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  BossExplosion_Update(p);
}

static void BossExplosion_InitFireball(BossExplosion* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  SetSpriteTableChara(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM199_BOSS_EXPLOSION, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  (p->spr).oam.priority = 1;
  (p->spr).mag.y = (p->spr).mag.x = Q8(0.063);
  p->angle = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  BossExplosion_Update(p);
}

// ボスの白い点滅の間隔を詰めていき, 詰まりきったら 128 フレームの間, 光の筋や煙, 誘爆, 火球を出し続ける
static void BossExplosion_UpdateMain(BossExplosion* p) {
  Boss* boss = (Boss*)p->owner;
  switch (p->mode[1]) {
    case 0: {
      if (p->work[2] < ++p->work[3]) {
        p->work[2]--;
        p->work[3] = 0;
        (boss->body).status |= BODY_STATUS_WHITE;
        (boss->body).prevStatus |= BODY_STATUS_WHITE;
        PaintEntityWhite((void*)boss);
        p->work[1] = 1;
      } else {
        (boss->body).status &= ~BODY_STATUS_WHITE;
        (boss->body).prevStatus &= ~BODY_STATUS_WHITE;
        UpdateEntityPaletteID((void*)boss);
        p->work[1] = 0;
      }
      if (p->work[2] <= 1) {
        p->timer = 128;
        PlaySound(SE_BOSS_EXPLODE);
        LOAD_OBJECT_GRAPHIC(OM238_BOSS_EXPLOSION_LIGHT);
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      Coords32 c;
      if ((p->work[2]++ & 3) > 1) {
        (boss->body).status |= BODY_STATUS_WHITE;
        (boss->body).prevStatus |= BODY_STATUS_WHITE;
        PaintEntityWhite((void*)boss);
        p->work[1] = 1;
      } else {
        (boss->body).status &= ~BODY_STATUS_WHITE;
        (boss->body).prevStatus &= ~BODY_STATUS_WHITE;
        UpdateEntityPaletteID((void*)boss);
        p->work[1] = 0;
      }
      if (p->timer == 40) {
        c = p->pos;
        BossExplosion_CreatePart((Entity*)boss, &c, BOSS_EXPLOSION_FIREBALL, 0);
      }
      if (p->timer % 18 == 0) {
        c.x = p->pos.x + PIXEL(64 - (RANDOM(gRng) & 0x7F));
        c.y = p->pos.y + PIXEL(64 - (RANDOM(gRng) & 0x7F));
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      }
      if (p->timer % 18 == 9) {
        c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
        c.y = p->pos.y + PIXEL(16 - (RANDOM(gRng) & 0x1F));
        BossExplosion_CreatePart((Entity*)p, &c, BOSS_EXPLOSION_MODE_2, RANDOM(gRng));
      }
      if (p->timer % 18 == 0) {
        PlaySound(SE_UNK_35);
      }
      if (p->timer % 6 == 0) {
        c = p->pos;
        BossExplosion_CreatePart((Entity*)p, &c, BOSS_EXPLOSION_LIGHT, (p->work[2] >> 1) & 3);
      }
      if (--p->timer == 0xFFFF) {
        (boss->body).status |= BODY_STATUS_WHITE;
        (boss->body).prevStatus |= BODY_STATUS_WHITE;
        PaintEntityWhite((void*)boss);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void BossExplosion_UpdateLight(BossExplosion* p) {
  UpdateSpriteAnimation(p);
  UNK_COORD(p)->x += Q8_MUL(0xFF - UNK_COORD(p)->x, Q8(0.313));
  UNK_COORD(p)->y += Q8_MUL(0xFF - UNK_COORD(p)->y, Q8(0.05));
  (p->spr).mag.x = UNK_COORD(p)->x;
  (p->spr).mag.y = UNK_COORD(p)->y;
  p->work[3]++;
  p->angle = p->work[3];
  p->work[2]--;
  if (p->work[2] == 0xFF) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

static void BossExplosion_UpdateMode2(BossExplosion* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

static void BossExplosion_UpdateFireball(BossExplosion* p) {
  Entity* boss = p->owner;
  UpdateSpriteAnimation(p);
  if ((p->spr).mag.x < Q8(2)) {
    (p->spr).mag.x += Q8(1) / 64;
    (p->spr).mag.y += Q8(1) / 64;
  }
  if (boss->mode[0] == ENTITY_EXIT) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    p->flags &= ~DISPLAY;
  }
}

static void BossExplosion_DeinitMain(BossExplosion* p) {
  Boss* boss = (Boss*)p->owner;
  if (p->mode[2] == 0) {
    p->work[2] = 0;
    p->mode[2]++;
  }
  if ((p->work[2]++ & 3) > 1) {
    (boss->body).status |= BODY_STATUS_WHITE;
    (boss->body).prevStatus |= BODY_STATUS_WHITE;
    PaintEntityWhite((void*)boss);
    p->work[1] = 1;
  } else {
    (boss->body).status &= ~BODY_STATUS_WHITE;
    (boss->body).prevStatus &= ~BODY_STATUS_WHITE;
    UpdateEntityPaletteID((void*)boss);
    p->work[1] = 0;
  }
  if (boss->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    SET_VFX_ROUTINE(p, ENTITY_EXIT);
  }
}

static void BossExplosion_DeinitLight(BossExplosion* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void BossExplosion_DeinitMode2(BossExplosion* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void BossExplosion_DeinitFireball(BossExplosion* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }
