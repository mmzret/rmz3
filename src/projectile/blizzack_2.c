#include "bg.h"
#include "blend.h"
#include "boss/blizzack.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "intr.h"
#include "memory.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "tile.h"
#include "trig.h"
#include "window.h"
#include "world.h"

// Blizzack関連なのは確定
// 0x34 (spr) は種類で使い方が違う, ブリザードとダブルブリザードは USE_COMMON_OAM_RENDERER を落として描画タスク (RenderData) として使い, ほかは Sprite
// ダブルブリザードは描画タスクにしたあとも UpdateSpriteAnimation を呼ぶので spr.spriteIdx (0x4E) が書かれる
// 同じ型に両方があるので ENTITY_RENDER_TASK にはしていない (保留)
typedef struct BlizzackProjectile2 {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  s32 floorY;         // 0xB8, 床の y, Blizzack から受け継ぐ
  s16 timer;          // 0xBC, 床の氷柱が立っている残りフレーム
  u8 unk_be[2];       // 0xBE
  s16 se;             // 0xC0, 鳴らしているブリザードの音
  u8 pattern;         // 0xC2, ダブルブリザードで氷塊を出す並び (sBlizzackDoubleBlizzardIceYs の行)
  u8 unk_c3;          // 0xC3
} BlizzackProjectile2;
static_assert(sizeof(BlizzackProjectile2) == sizeof(Projectile));

typedef void (*BlizzackProjectile2Func)(BlizzackProjectile2*);

static const BlizzackProjectile2Func sBlizzackProj2Inits[9];
static const BlizzackProjectile2Func sBlizzackProj2Updates[9];
static const BlizzackProjectile2Func sBlizzackProj2Dies[9];
static const HitboxDef sBlizzackProj2HitboxDefs[14];
static void BlizzackProj2_OnHitWindPush(HitboxBody* body, Coords32* r1, Coords32* r2);

void CreateBlizzackParticle(Coords32*, u8, u8, s16, s16);
static void BlizzackProj2_DieIceSpike(BlizzackProjectile2* p);
static void CreateBlizzackWindPush(Entity* q, u8 n);
static void CreateBlizzackSnowball(Coords32* c, u8 xflip, Entity* q);
static void CreateBlizzackIceChunk(Coords32* c, u8 xflip, Entity* q);
static const s32 sBlizzackDoubleBlizzardIceYs[3][10];
void BlizzackProj2_DrawBlizzard(void* t, Viewport* vp);

static void BlizzackProj2_Init(BlizzackProjectile2* p);
static void BlizzackProj2_Update(BlizzackProjectile2* p);
static void BlizzackProj2_Die(BlizzackProjectile2* p);

const ProjectileRoutine gBlizzackProjectile2Routine = {
    [ENTITY_INIT] = (void*)BlizzackProj2_Init,
    [ENTITY_UPDATE] = (void*)BlizzackProj2_Update,
    [ENTITY_DIE] = (void*)BlizzackProj2_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

BlizzackProjectile2* Unused_CreateBlizzackProj2(Entity* q, u8 kind1, u8 kind2) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = kind1, p->work[1] = kind2;
    p->owner = (void*)q;
    (p->pos) = q->pos;
    return p;
  }
  return NULL;
}

void CreateBlizzackIceBomb(Entity* q, u8 val) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 1, p->work[1] = val;
    p->owner = q;
    (p->pos) = q->pos;
  }
}

static void CreateBlizzackIceSpike(Entity* e, Entity* q) {
  BlizzackProjectile2* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 2, p->work[1] = 0;
    p->owner = q;
    SET_FACING(p, VELOCITY(e)->x > 0);
    p->pos = e->pos;
    p->pos.y = ((BlizzackProjectile2*)e)->floorY;
  }
}

void CreateBlizzackBlizzard(Entity* q) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 3, p->work[1] = 0;
    p->owner = q;
    (p->pos) = q->pos;
  }
}

void CreateBlizzackDoubleBlizzard(Entity* q) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 4, p->work[1] = 0;
    p->owner = q;
    (p->pos) = q->pos;
  }
}

static void CreateBlizzackIceChunk(Coords32* c, u8 xflip, Entity* q) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 5, p->work[1] = 0;
    p->pos = *c;
    SET_FACING(p, xflip);
    p->owner = q;
  }
}

static void CreateBlizzackSnowball(Coords32* c, u8 xflip, Entity* q) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 6, p->work[1] = 0;
    p->pos = *c;
    SET_FACING(p, xflip);
    p->owner = q;
    p->link = q->owner;
  }
}

static void CreateBlizzackWindPush(Entity* q, u8 n) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 7, p->work[1] = n;
    p->pos = q->pos;
    SET_FACING(p, (q->flags & X_FLIP) != 0);
    p->owner = q;
  }
}

static BlizzackProjectile2* CreateBlizzackFreezeIce(Entity* q) {
  BlizzackProjectile2* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_32);
    p->work[0] = 8, p->work[1] = 0;
    p->owner = q;
    return p;
  }
  return NULL;
}

static void BlizzackProj2_Init(BlizzackProjectile2* p) { (sBlizzackProj2Inits[p->work[0]])(p); }

static void BlizzackProj2_Update(BlizzackProjectile2* p) { (sBlizzackProj2Updates[p->work[0]])(p); }

static void BlizzackProj2_Die(BlizzackProjectile2* p) { (sBlizzackProj2Dies[p->work[0]])(p); }

static void BlizzackProj2_InitKind0(BlizzackProjectile2* p) {}

static void BlizzackProj2_UpdateKind0(BlizzackProjectile2* p) {}

static void BlizzackProj2_DieKind0(BlizzackProjectile2* p) {}

// ゼロへ向けて撃つ氷の弾, 向きは前方の決まった範囲に収める
static void BlizzackProj2_InitIceBomb(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  s32 angle;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 8));
  INIT_BODY(p, &sBlizzackProj2HitboxDefs[0], 64, NULL);
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->pos.x = q->pos.x;
  p->pos.y = q->pos.y - PIXEL(16);
  p->floorY = q->floorY;
  if (p->flags & X_FLIP) {
    if (p->work[1] > 0x80) {
      p->work[1] = 0x80;
    } else if (p->work[1] < 0x50) {
      p->work[1] = 0x50;
    }
  } else {
    if (p->work[1] > 0xC0) {
      p->work[1] = 0xC0;
    } else if (p->work[1] < 0x80) {
      p->work[1] = 0x80;
    }
  }
  VELOCITY(p)->x = COS(angle = p->work[1] + 0xC0) * 5;
  VELOCITY(p)->y = SIN(angle) * 5;
  BlizzackProj2_Update(p);
}

// まっすぐ飛び, 床に落ちたら霜を散らしてから氷柱を立てる, 床より上で当たったらそのまま消える
static void BlizzackProj2_UpdateIceBomb(BlizzackProjectile2* p) {
  UpdateSpriteAnimation(p);
  if (p->mode[1] == 0) {
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
    if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
      EXIT_BODY(p);
      p->flags &= ~DISPLAY;
      p->work[2] = 32;
      if (p->pos.y < p->floorY) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        UpdateSpriteAnimation(p);
      } else {
        p->mode[1]++;
      }
    }
  } else {
    if ((p->work[2] & 7) == 0) {
      Coords32 c;
      c.x = p->pos.x;
      c.y = Collision_FindFloorY(c.x, p->pos.y);
      CreateBlizzackParticle(&c, 0, 0, PIXEL(1), 0);
      CreateBlizzackParticle(&c, 0, 0, -PIXEL(1), 0);
      CreateBlizzackParticle(&c, 0, 1, RANDOM(gRng) & 0x3F, -(RANDOM(gRng) & 0x7F));
      CreateBlizzackParticle(&c, 0, 1, -(RANDOM(gRng) & 0x3F), -(RANDOM(gRng) & 0x7F));
    }
    if (--p->work[2] == 0xFF) {
      CreateBlizzackIceSpike((Entity*)p, p->owner);
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    }
  }
}

static void BlizzackProj2_DieIceBomb(BlizzackProjectile2* p) { SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT); }

static void BlizzackProj2_InitIceSpike(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 1));
  INIT_BODY(p, &sBlizzackProj2HitboxDefs[2], 6, NULL);
  p->renderPrio = 9;
  p->work[2] = 48;
  q->iceSpikeCount++;
  BlizzackProj2_Update(p);
}

// 床の氷柱, 触れたゼロを凍らせて沈め, 攻撃で割られるか時間切れで消える
static void BlizzackProj2_UpdateIceSpike(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  u32* status = &(p->body).status;
  if (*status & BODY_STATUS_DEAD) {
    PlaySound(SE_ICE_BREAK);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    BlizzackProj2_DieIceSpike(p);
    return;
  }
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      if (*status & BODY_STATUS_BINDING) {
        Player* z = (Player*)((p->body).bindPair)->owner;
        p->link = (Entity*)CreateBlizzackFreezeIce((Entity*)p);
        q->zeroFrozen = 1;
        p->mode[1] = 2;
        p->flags &= ~DISPLAY;
        p->pos.x = z->pos.x;
        p->pos.y = z->pos.y;
        PlaySound(SE_ICE_40);
      } else if (--p->work[2] == 0xFF) {
        p->mode[1] = 1;
        Hitbox_SetDefs(&p->body, &sBlizzackProj2HitboxDefs[4]);
        p->timer = 512;
      }
      break;
    }
    case 1: {
      if (--p->timer == -1) {
        PlaySound(SE_ICE_BREAK);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        BlizzackProj2_DieIceSpike(p);
      }
      break;
    }
    case 2: {
      if (*status & BODY_STATUS_BINDING) {
        Player* z = (Player*)((p->body).bindPair)->owner;
        if (z->kind == ENTITY_PLAYER) {
          ZERO_B4(z)->struggleRequest = 1;
          ZERO_B4(z)->struggleMotion = 0;
          z->pos.y += PIXEL(2);
          if (Collision_FindFloorY(z->pos.x, z->pos.y) < z->pos.y) {
            z->pos.y = Collision_FindFloorY(z->pos.x, z->pos.y);
          }
          p->pos = z->pos;
          if ((z->body).status & BODY_STATUS_WHITE) {
            EXIT_BODY(p);
          }
        } else {
          EXIT_BODY(p);
        }
      } else {
        p->work[1] = 1;
        p->link->work[1] = 1;
        q->zeroFrozen = 0;
        PlaySound(SE_ICE_BREAK);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        BlizzackProj2_DieIceSpike(p);
      }
      break;
    }
  }
}

// 割られた氷柱は氷の粒を散らし, 氷柱の数を減らして消える
static void BlizzackProj2_DieIceSpike(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  if (p->work[1] == 0) {
    CreateBlizzackParticle(&p->pos, 1, 0, 0, -((RANDOM(gRng) & 0x3FF) + 0x100));
    CreateBlizzackParticle(&p->pos, 1, 2, (RANDOM(gRng) & 0x7F) + 0x80, -((RANDOM(gRng) & 0x3FF) + 0x100));
    CreateBlizzackParticle(&p->pos, 1, 3, (RANDOM(gRng) & 0xFF) + 0x100, -((RANDOM(gRng) & 0x3FF) + 0x100));
    CreateBlizzackParticle(&p->pos, 1, 3, -((RANDOM(gRng) & 0x7F) + 0x80), -((RANDOM(gRng) & 0x3FF) + 0x100));
    CreateBlizzackParticle(&p->pos, 1, 1, -((RANDOM(gRng) & 0xFF) + 0x100), -((RANDOM(gRng) & 0x3FF) + 0x100));
  }
  q->iceSpikeCount--;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// Blizzack の前にブリザードの風を出し, 風の BG を半透明で表示する
static void BlizzackProj2_InitBlizzard(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG2_ON | DISPCNT_WIN0_ON;
  SetTaskCallback((void*)&p->spr, BlizzackProj2_DrawBlizzard);
  (p->spr).sprites = (void*)p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL;
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(8, 16);
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = 0xFF;
  gWindowRegBuffer.winin[2] &= ~WINOUT_WIN01_BG2;
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(30);
    VELOCITY(p)->x = -2;
  } else {
    p->pos.x -= PIXEL(30);
    VELOCITY(p)->x = 2;
  }
  p->pos.y -= PIXEL(38);
  p->work[2] = 180;
  p->work[3] = 0;
  p->se = PlaySound(SE_BLIZZACK_BLIZARD);
  CreateBlizzackWindPush((Entity*)p, 0);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  BlizzackProj2_Update(p);
}

// 雪の粒を出し続け, 180 フレーム経つか Blizzack が倒れるかリコイルロッドで押し返されたら止む
static void BlizzackProj2_UpdateBlizzard(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  p->work[3] += VELOCITY(p)->x;
  if ((p->work[2] & 7) == 0) {
    Coords32 c;
    if (p->flags & X_FLIP) {
      c.x = p->pos.x + PIXEL(16);
    } else {
      c.x = p->pos.x - PIXEL(16);
    }
    c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x3F) + PIXEL(31);
    CreateBlizzackSnowball(&c, (p->flags & X_FLIP) != 0, (Entity*)p);
  }
  if ((--p->work[2] == 0xFF) || (q->mode[0] >= ENTITY_DIE) || (q->mode[1] == 19)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    BlizzackProj2_Die(p);
  }
}

// 風の BG とウィンドウを元に戻し, 音を止めて消える
static void BlizzackProj2_DieBlizzard(BlizzackProjectile2* p) {
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xFE;
  StopSound(p->se);
  p->flags &= ~DISPLAY;
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// ダブルブリザードの風を出す, 氷塊を出す並びは 3 通りから選ぶ
static void BlizzackProj2_InitDoubleBlizzard(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG2_ON | DISPCNT_WIN0_ON;
  SetTaskCallback((void*)&p->spr, BlizzackProj2_DrawBlizzard);
  (p->spr).sprites = (void*)p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL;
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(8, 16);
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = 0xFF;
  gWindowRegBuffer.winin[2] &= ~WINOUT_WIN01_BG2;
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(30);
    VELOCITY(p)->x = -3;
  } else {
    p->pos.x -= PIXEL(30);
    VELOCITY(p)->x = 3;
  }
  p->pos.y -= PIXEL(30);
  p->work[2] = 180;
  p->work[3] = 0;
  p->se = -1;
  p->se = PlaySound(SE_BLIZZACK_BLIZARD);
  p->pattern = RANDOM(gRng) % 3;
  CreateBlizzackWindPush((Entity*)p, 1);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  BlizzackProj2_Update(p);
}

// 決まった並びで氷塊を飛ばし, 180 フレーム経つか Blizzack が倒れるかリコイルロッドで押し返されたら止む
static void BlizzackProj2_UpdateDoubleBlizzard(BlizzackProjectile2* p) {
  Blizzack* q = (Blizzack*)p->owner;
  UpdateSpriteAnimation(p);
  p->work[3] += VELOCITY(p)->x;
  if (p->work[2] % 24 == 0) {
    Coords32 c;
    s32 y;
    if (p->flags & X_FLIP) {
      c.x = p->pos.x + PIXEL(16);
    } else {
      c.x = p->pos.x - PIXEL(16);
    }
    y = sBlizzackDoubleBlizzardIceYs[p->pattern][p->work[2] / 24];
    if (y != -1) {
      c.y = p->pos.y + y;
      CreateBlizzackIceChunk(&c, (p->flags & X_FLIP) != 0, (Entity*)p);
    }
  }
  if ((--p->work[2] == 0xFF) || (q->mode[0] >= ENTITY_DIE) || (q->mode[1] == 19)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    BlizzackProj2_Die(p);
  }
}

// 風の BG とウィンドウを元に戻し, 音を止めて消える
static void BlizzackProj2_DieDoubleBlizzard(BlizzackProjectile2* p) {
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xFE;
  StopSound(p->se);
  p->flags &= ~DISPLAY;
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void BlizzackProj2_InitIceChunk(BlizzackProjectile2* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 2));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sBlizzackProj2HitboxDefs[8], 64, NULL);
  VELOCITY(p)->x = 160;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  BlizzackProj2_Update(p);
}

// 風に乗って加速しながら飛び, 壁に当たるかダブルブリザードが止むと消える
static void BlizzackProj2_UpdateIceChunk(BlizzackProjectile2* p) {
  Entity* q = (Entity*)p->owner;
  UpdateSpriteAnimation(p);
  if (p->mode[1] == 0) {
    VELOCITY(p)->x += 16;
    if (VELOCITY(p)->x > PIXEL(2.5)) {
      VELOCITY(p)->x = PIXEL(2.5);
    }
    if (q->mode[0] >= ENTITY_DIE) {
      p->mode[1]++;
      p->work[2] = 0;
      EXIT_BODY(p);
    }
  } else {
    if ((p->work[2] & 3) >= 2) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
    if (p->work[2]++ > 16) {
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    }
  }
  if (p->flags & X_FLIP) {
    p->pos.x += VELOCITY(p)->x;
  } else {
    p->pos.x -= VELOCITY(p)->x;
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void BlizzackProj2_DieIceChunk(BlizzackProjectile2* p) { SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT); }

static void BlizzackProj2_InitSnowball(BlizzackProjectile2* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 7));
  INIT_BODY(p, &sBlizzackProj2HitboxDefs[10], 64, NULL);
  VELOCITY(p)->x = 128;
  VELOCITY(p)->y = 0;
  p->work[2] = 0;
  p->work[3] = 0;
  BlizzackProj2_Update(p);
}

// 風に乗って飛ぶ雪玉, ゼロに当たるとくっついて動きを遅くし, 連打か時間切れで落ちる
static void BlizzackProj2_UpdateSnowball(BlizzackProjectile2* p) {
  Entity* q = (Entity*)p->owner;
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      VELOCITY(p)->x += 16;
      if (VELOCITY(p)->x > PIXEL(2.5)) {
        VELOCITY(p)->x = PIXEL(2.5);
      }
      if (q->mode[0] >= ENTITY_DIE) {
        EXIT_BODY(p);
        p->mode[1] = 1;
      } else if ((p->body).status & BODY_STATUS_HIT) {
        // IDIOM(plus-minus-n)
        UNK_COORD(p)->x = PIXEL(JITTER(gRng, 7));
        UNK_COORD(p)->y = PIXEL(RANDOM(gRng) % 20 + 4);
        if (pZero2 != NULL) {
          Player_AddSlowdown(pZero2, 8);
        }
        EXIT_BODY(p);
        p->mode[1] = 2;
      }
      break;
    }
    case 1: {
      if ((p->work[2] & 3) >= 2) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags |= DISPLAY;
      }
      if (p->work[2]++ > 16) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 2: {
      if (pZero2 == NULL) {
        VELOCITY(p)->x = 0;
        VELOCITY(p)->y = PIXEL(2);
      } else if (((pZero2->body).status & BODY_STATUS_DEAD) || ((pZero2->body).hp == 0)) {
        VELOCITY(p)->x = 0;
        VELOCITY(p)->y = PIXEL(2);
      } else {
        if (pZero2->flags & X_FLIP) {
          p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
        } else {
          p->pos.x = pZero2->pos.x - UNK_COORD(p)->x;
        }
        p->pos.y = pZero2->pos.y - UNK_COORD(p)->y;
        p->work[2] += Player_CountButtonMashing(pZero2);
        if ((p->work[2] <= 16) && (p->work[3]++ <= 240)) {
          break;
        }
        VELOCITY(p)->x = 0;
        VELOCITY(p)->y = PIXEL(2);
        Player_RemoveSlowdown(pZero2, 8);
      }
      p->mode[1] = 3;
      break;
    }
  }
  if (p->flags & X_FLIP) {
    p->pos.x += VELOCITY(p)->x;
  } else {
    p->pos.x -= VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void BlizzackProj2_DieSnowball(BlizzackProjectile2* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void BlizzackProj2_InitWindPush(BlizzackProjectile2* p) {
  p->flags |= FLIPABLE;
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sBlizzackProj2HitboxDefs[6], 64, BlizzackProj2_OnHitWindPush);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  BlizzackProj2_Update(p);
}

// ゼロの x に付いていくが風の出どころより後ろには行かない, 風が止んだら消える
static void BlizzackProj2_UpdateWindPush(BlizzackProjectile2* p) {
  Entity* q = (Entity*)p->owner;
  UpdateSpriteAnimation(p);
  p->pos.x = pZero2->pos.x;
  if (p->flags & X_FLIP) {
    if (p->pos.x < q->pos.x) {
      p->pos.x = q->pos.x;
    }
  } else {
    if (p->pos.x > q->pos.x) {
      p->pos.x = q->pos.x;
    }
  }
  if (q->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void BlizzackProj2_DieWindPush(BlizzackProjectile2* p) { SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT); }

static void BlizzackProj2_InitFreezeIce(BlizzackProjectile2* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM098_BLIZZACK_ICE, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, (pZero2->flags & X_FLIP) != 0);
  p->work[1] = 0;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  BlizzackProj2_Update(p);
}

// 凍らされたゼロに重ねて点滅させる氷, 氷柱が解けたら割れる
static void BlizzackProj2_UpdateFreezeIce(BlizzackProjectile2* p) {
  UpdateSpriteAnimation(p);
  if (p->work[2]++ & 1) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
  }
  p->pos.x = pZero2->pos.x;
  p->pos.y = pZero2->pos.y - PIXEL(8);
  if (p->work[1] != 0) {
    PlaySound(SE_ICE_BREAK);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

// 割れて氷の粒を散らす
static void BlizzackProj2_DieFreezeIce(BlizzackProjectile2* p) {
  CreateBlizzackParticle(&p->pos, 1, 0, 0, -((RANDOM(gRng) & 0x3FF) + 0x100));
  CreateBlizzackParticle(&p->pos, 1, 2, (RANDOM(gRng) & 0x7F) + 0x80, -((RANDOM(gRng) & 0x3FF) + 0x100));
  CreateBlizzackParticle(&p->pos, 1, 3, (RANDOM(gRng) & 0xFF) + 0x100, -((RANDOM(gRng) & 0x3FF) + 0x100));
  CreateBlizzackParticle(&p->pos, 1, 1, (RANDOM(gRng) & 0xFF) + 0x100, -((RANDOM(gRng) & 0x3FF) + 0x100));
  CreateBlizzackParticle(&p->pos, 1, 3, -((RANDOM(gRng) & 0x7F) + 0x80), -((RANDOM(gRng) & 0x3FF) + 0x100));
  CreateBlizzackParticle(&p->pos, 1, 1, -((RANDOM(gRng) & 0xFF) + 0x100), -((RANDOM(gRng) & 0x3FF) + 0x100));
  CreateBlizzackParticle(&p->pos, 1, 3, -((RANDOM(gRng) & 0xFF) + 0x100), -((RANDOM(gRng) & 0x3FF) + 0x100));
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 風に触れたゼロを Blizzack の向きへ押す, ダブルブリザードの方が強い
static void BlizzackProj2_OnHitWindPush(HitboxBody* body, Coords32* r1, Coords32* r2) {
  BlizzackProjectile2* p = (BlizzackProjectile2*)body->owner;
  Player* z = (Player*)body->opponent->owner;
  if (z->kind == ENTITY_PLAYER) {
    s32 speed = (p->work[1] == 0) ? PIXEL(1.5) : PIXEL(2.5);
    if (p->flags & X_FLIP) {
      ZERO_B4(z)->horizontalSlide = speed;
    } else {
      ZERO_B4(z)->horizontalSlide = -speed;
    }
  }
}

// ブリザードの風の BG2 を, 出どころから離れるほど広がる形の窓 (WIN1) で切り抜き, HBlank DMA で流す
void BlizzackProj2_DrawBlizzard(void* t, Viewport* vp) {
  u16 lines[40];
  PixelCoords* lt = &vp->topLeft;
  BlizzackProjectile2* p = (BlizzackProjectile2*)((Sprite*)t)->sprites;
  if (p->mode[0] <= ENTITY_UPDATE) {
    s32 y = (p->pos.y - lt->y) >> 8;
    s32 top, bottom, x, i, line;
    u16* buf;
    if (p->work[2] < 20) {
      top = y - p->work[2] * 2;
      bottom = y + p->work[2] * 2;
    } else if (p->work[2] < 160) {
      top = y - 40;
      bottom = y + 40;
    } else {
      top = y - (181 - p->work[2]) * 2;
      bottom = y + (181 - p->work[2]) * 2;
    }
    if (top >= DISPLAY_HEIGHT) {
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
      return;
    }
    gVideoRegBuffer.dispcnt |= DISPCNT_BG2_ON | DISPCNT_WIN0_ON;
    if (top < 0) {
      top = 0;
    }
    if (bottom >= DISPLAY_HEIGHT) {
      bottom = DISPLAY_HEIGHT - 1;
    }
    gWindowRegBuffer.winV.half[1] = WIN_RANGE2(top, bottom & 0xFF);
    SHADOW_BGHOFS(2) = (lt->x >> 8) + p->work[3];
    SHADOW_BGVOFS(2) = 40 - y;
    if (p->flags & X_FLIP) {
      x = (p->pos.x - lt->x) >> 8;
      if (x > DISPLAY_WIDTH) {
        gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
        return;
      }
      for (i = 0; i < 40; i++) {
        s32 left = x + ((i * i) >> 5);
        if (left < 0) {
          left = 0;
        } else if (left > DISPLAY_WIDTH) {
          left = DISPLAY_WIDTH;
        }
        lines[i] = WIN_RANGE(left, DISPLAY_WIDTH);
      }
    } else {
      x = (p->pos.x - lt->x) >> 8;
      if (x < 0) {
        gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
        return;
      }
      for (i = 0; i < 40; i++) {
        s32 right = x - ((i * i) >> 5);
        if (right < 0) {
          right = 0;
        } else if (right > DISPLAY_WIDTH) {
          right = DISPLAY_WIDTH;
        }
        lines[i] = right;
      }
    }
    buf = Malloc(DISPLAY_HEIGHT * 2);
    if (buf != NULL) {
      MemFill32(0, buf, DISPLAY_HEIGHT * 2);
      for (i = 0; i < 40; i++) {
        line = y - i;
        if (line < 0) break;
        buf[line] = lines[i];
      }
      for (i = 0; i < 40; i++) {
        line = y + i;
        if (line > DISPLAY_WIDTH) break;
        buf[line] = lines[i];
      }
      Intr_RequestRaster16(buf, REG_ADDR_WIN1H, 2);
    }
  }
}

static const BlizzackProjectile2Func sBlizzackProj2Inits[9] = {
    BlizzackProj2_InitKind0,
    BlizzackProj2_InitIceBomb,
    BlizzackProj2_InitIceSpike,
    BlizzackProj2_InitBlizzard,
    BlizzackProj2_InitDoubleBlizzard,
    BlizzackProj2_InitIceChunk,
    BlizzackProj2_InitSnowball,
    BlizzackProj2_InitWindPush,
    BlizzackProj2_InitFreezeIce,
};

static const BlizzackProjectile2Func sBlizzackProj2Updates[9] = {
    BlizzackProj2_UpdateKind0,
    BlizzackProj2_UpdateIceBomb,
    BlizzackProj2_UpdateIceSpike,
    BlizzackProj2_UpdateBlizzard,
    BlizzackProj2_UpdateDoubleBlizzard,
    BlizzackProj2_UpdateIceChunk,
    BlizzackProj2_UpdateSnowball,
    BlizzackProj2_UpdateWindPush,
    BlizzackProj2_UpdateFreezeIce,
};

static const BlizzackProjectile2Func sBlizzackProj2Dies[9] = {
    BlizzackProj2_DieKind0,
    BlizzackProj2_DieIceBomb,
    BlizzackProj2_DieIceSpike,
    BlizzackProj2_DieBlizzard,
    BlizzackProj2_DieDoubleBlizzard,
    BlizzackProj2_DieIceChunk,
    BlizzackProj2_DieSnowball,
    BlizzackProj2_DieWindPush,
    BlizzackProj2_DieFreezeIce,
};

static const HitboxDef sBlizzackProj2HitboxDefs[14] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(32), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     bindFlags : 0x41,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(80)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), -PIXEL(1), -PIXEL(1)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

// ダブルブリザードで 24 フレームごとに出す氷塊の y の位置, -1 なら出さない
static const s32 sBlizzackDoubleBlizzardIceYs[3][10] = {
    {PIXEL(24), PIXEL(24), -1, -PIXEL(24), 0, 0,         PIXEL(24),  0, 0,         PIXEL(24) },
    {PIXEL(24), 0,         -1, -PIXEL(24), 0, PIXEL(24), -PIXEL(24), 0, PIXEL(24), -PIXEL(24)},
    {0,         0,         -1, PIXEL(24),  0, -1,        -PIXEL(24), 0, -1,        -PIXEL(24)},
};
