#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "world.h"

typedef struct WormerSnowBall {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} WormerSnowBall;
static_assert(sizeof(WormerSnowBall) == sizeof(Enemy));

void CreateIceballParticle2(s32, s32);
void CreateIceballParticle4(s32, s32);

typedef void (*WormerSnowBallFunc)(WormerSnowBall*);

void WormerSnowBall_Init(WormerSnowBall* p);
void WormerSnowBall_Update(WormerSnowBall* p);
void WormerSnowBall_Die(WormerSnowBall* p);

const EnemyRoutine gWormerSnowBallRoutine = {
    [ENTITY_INIT] = (void*)WormerSnowBall_Init,
    [ENTITY_UPDATE] = (void*)WormerSnowBall_Update,
    [ENTITY_DIE] = (void*)WormerSnowBall_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void WormerSnowBall_CheckStick(WormerSnowBall* p);
void nop_0807b308(WormerSnowBall* p);

static const WormerSnowBallFunc sWormerSnowBallUpdates1[4] = {
    WormerSnowBall_CheckStick,
    WormerSnowBall_CheckStick,
    nop_0807b308,
    nop_0807b308,
};

void WormerSnowBall_Mode0(WormerSnowBall* p);
void WormerSnowBall_Mode1(WormerSnowBall* p);
void WormerSnowBall_Mode2(WormerSnowBall* p);
void WormerSnowBall_Mode3(WormerSnowBall* p);

static const WormerSnowBallFunc sWormerSnowBallUpdates2[4] = {
    WormerSnowBall_Mode0,
    WormerSnowBall_Mode1,
    WormerSnowBall_Mode2,
    WormerSnowBall_Mode3,
};

void WormerSnowBall_Death0(WormerSnowBall* p);
void WormerSnowBall_Death2(WormerSnowBall* p);

static const WormerSnowBallFunc sWormerSnowBallDeads[3] = {
    WormerSnowBall_Death0,
    WormerSnowBall_Death0,
    WormerSnowBall_Death2,
};

static const HitboxDef sWormerSnowBallHitboxDefs[17] = {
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
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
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
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
     },
};

static const u8 sWormerSnowBallInitModes[4] = {0, 1, 3, 0};

// ワーマーが落とす雪の塊を作る
void CreateWormerSnowChunk(s32 x, s32 y) {
  WormerSnowBall* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_WORMER_SNOW_BALL);
    p->work[0] = 0;
    p->pos.x = x;
    p->pos.y = y;
  }
}

// ワーマーが転がす大きな雪玉を作る
void CreateWormerSnowBall(s32 x, s32 y, s32 dx, s32 dy) {
  WormerSnowBall* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_WORMER_SNOW_BALL);
    p->work[0] = 2;
    p->pos.x = x;
    p->pos.y = y;
    VELOCITY(p)->x = dx;
    VELOCITY(p)->y = dy;
  }
}

// 画面の上から揺れながら落ちてくる雪を作る
void CreateWormerSnowflake(s32 x, s32 y) {
  WormerSnowBall* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_WORMER_SNOW_BALL);
    p->work[0] = 1;
    p->pos.x = x;
    p->pos.y = y;
  }
}

static void WormerSnowBall_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されていれば種類ごとの Die へ移って TRUE を返す
static bool8 WormerSnowBall_CheckDeath(WormerSnowBall* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = p->work[0];
    WormerSnowBall_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 種類 (work[0]) ごとのモードと HP で当たり判定を付けて最初の更新をする
void WormerSnowBall_Init(WormerSnowBall* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sWormerSnowBallInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == 0 || p->work[0] == 1) {
    INIT_BODY(p, sWormerSnowBallHitboxDefs, 2, NULL);
  } else {
    INIT_BODY(p, sWormerSnowBallHitboxDefs, 6, NULL);
  }
  HitboxBody_SetOnHit(WormerSnowBall_OnHit, &p->body);
  WormerSnowBall_Update(p);
}

// 倒されていなければ今のモードの処理をする
void WormerSnowBall_Update(WormerSnowBall* p) {
  bool8 isDead = WormerSnowBall_CheckDeath(p);
  if (!isDead) {
    (sWormerSnowBallUpdates1[p->mode[1]])(p);
    (sWormerSnowBallUpdates2[p->mode[1]])(p);
  }
}

// 種類ごとの倒されたときの処理をする
void WormerSnowBall_Die(WormerSnowBall* p) { (sWormerSnowBallDeads[p->mode[1]])(p); }

void nop_0807b308(WormerSnowBall* p) {}

// ゼロに当たったら, くっつくモード 2 へ
void WormerSnowBall_CheckStick(WormerSnowBall* p) {
  if ((p->body).status & BODY_STATUS_HIT) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// ランダムな勢いで左へ飛んで落ち, 画面から離れたら消える
void WormerSnowBall_Mode0(WormerSnowBall* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerSnowBallHitboxDefs[1]);
      VELOCITY(p)->y = -PIXEL(5);
      VELOCITY(p)->x = -(RANDOM(gRng) % PIXEL(3));
      SetSpriteAnimation(p, MOTION(OM064_ICE_BALL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(4)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        break;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 左右に揺れながらゆっくり落ち, 地形に当たったら消える
void WormerSnowBall_Mode1(WormerSnowBall* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerSnowBallHitboxDefs[1]);
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(OM064_ICE_BALL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2] += 6;
      p->pos.x += SIN(p->work[2]) / 4;
      p->pos.y += PIXEL(0.375);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = p->work[0];
        break;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロに当たったらくっついて動きを遅くし, 128 フレーム経つか連打で外されるかゼロが倒れたら消える
void WormerSnowBall_Mode2(WormerSnowBall* p) {
  switch (p->mode[2]) {
    case 0: {
      CreateIceballParticle2(p->pos.x, p->pos.y);
      p->renderPrio = 15;
      EXIT_BODY(p);
      Player_AddSlowdown(pZero2, 24);
      p->work[2] = 128;
      VELOCITY(p)->x = 24;
      UNK_COORD(p)->x = p->pos.x - pZero2->pos.x;
      if (UNK_COORD(p)->x < -PIXEL(10)) {
        UNK_COORD(p)->x = -PIXEL(10);
      } else if (UNK_COORD(p)->x > PIXEL(10)) {
        UNK_COORD(p)->x = PIXEL(10);
      }
      UNK_COORD(p)->y = p->pos.y - pZero2->pos.y;
      if (UNK_COORD(p)->y < -PIXEL(24)) {
        UNK_COORD(p)->y = -PIXEL(24);
      } else if (UNK_COORD(p)->y > 0) {
        UNK_COORD(p)->y = 0;
      }
      SetSpriteAnimation(p, MOTION(OM064_ICE_BALL, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
      p->pos.y = pZero2->pos.y + UNK_COORD(p)->y;
      p->work[2]--;
      VELOCITY(p)->x -= Player_CountButtonMashing(pZero2);
      if (p->work[2] == 0 || VELOCITY(p)->x < 0 || ((pZero2->body).status & BODY_STATUS_DEAD) || (pZero2->body).hp == 0) {
        Player_RemoveSlowdown(pZero2, 24);
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = p->work[0];
        WormerSnowBall_Die(p);
        break;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 大きな雪玉, 落ちて着地したら転がりながら大きくなり, 坂で加減速して, 画面から離れたら消える
void WormerSnowBall_Mode3(WormerSnowBall* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerSnowBallHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM064_ICE_BALL, 4));
      UNK_COORD(p)->y = PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + UNK_COORD(p)->y);
      if (dy < 0) {
        VELOCITY(p)->y = 0;
        p->pos.y += dy;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      EnableSpriteAnimation_Affine(p);
      p->work[2] = 128;
      UNK_COORD(p)->x = 0;
      SetSpriteAnimation(p, MOTION(OM064_ICE_BALL, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      Hitbox_SetDefs(&p->body, &sWormerSnowBallHitboxDefs[((p->work[2] - 128) / 21) * 2 + 3]);
      if (p->work[2] != 255) p->work[2]++;
      (p->spr).mag.x = p->work[2];
      (p->spr).mag.y = p->work[2];
      UNK_COORD(p)->y = p->work[2] * 12;
      UNK_COORD(p)->x += VELOCITY(p)->x;
      p->angle = (UNK_COORD(p)->x >> 8) * 2;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 48;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + UNK_COORD(p)->y);
      if (dy < 0) {
        VELOCITY(p)->y = 0;
        p->pos.y += dy;
        if (VELOCITY(p)->x < 0) {
          dy = Collision_FindFloorY(p->pos.x - 48, p->pos.y + UNK_COORD(p)->y);
          dy -= p->pos.y + UNK_COORD(p)->y;
          if (dy < 0) dy /= 4;
          VELOCITY(p)->x -= dy;
        } else {
          dy = Collision_FindFloorY(p->pos.x + 48, p->pos.y + UNK_COORD(p)->y);
          dy -= p->pos.y + UNK_COORD(p)->y;
          if (dy < 0) dy /= 4;
          VELOCITY(p)->x += dy;
        }
        if (VELOCITY(p)->x < -PIXEL(2)) VELOCITY(p)->x = -PIXEL(2);
        if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
      }
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 当たり判定を消して氷の粒を散らして消える
void WormerSnowBall_Death0(WormerSnowBall* p) {
  EXIT_BODY(p);
  CreateIceballParticle2(p->pos.x, p->pos.y);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// スコアとディスクの判定をしてから, 当たり判定を消して氷の粒を散らして消える
void WormerSnowBall_Death2(WormerSnowBall* p) {
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  EXIT_BODY(p);
  CreateIceballParticle4(p->pos.x, p->pos.y);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}
