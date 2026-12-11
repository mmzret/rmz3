#include "bg.h"
#include "enemy/omega_zx_x.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "palette.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx/battle.h"
#include "vfx/triple_laser_window.h"
#include "window.h"
#include "world.h"

typedef struct OmegaZXProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 offset;    // 0xB4, バインディングボールが捕まえたゼロとの位置の差
  MotionID unk_bc;    // 0xBC
  u8 unk_be[6];       // 0xBE
} OmegaZXProjectile;
static_assert(sizeof(OmegaZXProjectile) == sizeof(Projectile));

// OmegaZXProjectile.work[0], 種類
enum {
  KIND_EXCEED_BUSTER_SHOT = 0,    // X が奥のバスターから 3 連続で撃つエクシードバスターの弾
  KIND_BINDING_BALL_CHARGE,       // バインディングボールを撃つ前に Omega に重なる光
  KIND_BINDING_BALL_GLOW,         // バインディングボールに重なって点滅する光
  KIND_BINDING_BALL,              // バインディングボール
  KIND_SPARK_CHASER,              // スパークチェイサー
  KIND_SPARK,                     // スパークチェイサーが置く火花
  KIND_TRIPLE_LASER,              // トリプルレーザー, レーザー自身にはダメージがない
  KIND_TRIPLE_LASER_IMPACT,       // トリプルレーザーが着弾した所に広がる光, ダメージはこちらにある
  KIND_EXCEED_BUSTER_NEO_HITBOX,  // X が撃つエクシードバスターネオ (極太の光線) の当たり判定
};

u8* PTR_020302c0 = NULL;  // 0x020302C0, TripleLaserWindow.u.laser.unk_7c
s32 PTR_020302c4 = 0;     // 0x020302C4
s32 s32_020302c8 = 0;     // 0x020302C8
u32 u32_020302cc = 0;     // 0x020302CC
s32 u32_020302d0 = 0;     // 0x020302D0
s32 u32_020302d4 = 0;     // 0x020302D4
s32 u32_020302d8 = 0;     // 0x020302D8
s32 u32_020302dc = 0;     // 0x020302DC
u32 u32_020302e0 = 0;     // 0x020302E0
s32 s32_020302e4 = 0;     // 0x020302E4
s32 s32_020302e8 = 0;     // 0x020302E8

typedef void (*OmegaZXProjectileFunc)(OmegaZXProjectile*);
static const OmegaZXProjectileFunc sOmegaZXProjUpdates[9];
static const HitboxDef sOmegaZXProjHitboxDefs[26];

static void OmegaZXProj_Init(OmegaZXProjectile*);
static void OmegaZXProj_Update(OmegaZXProjectile*);
static void OmegaZXProj_Die(OmegaZXProjectile*);

const ProjectileRoutine gOmegaZXProjectileRoutine = {
    [ENTITY_INIT] = (void*)OmegaZXProj_Init,
    [ENTITY_UPDATE] = (void*)OmegaZXProj_Update,
    [ENTITY_DIE] = (void*)OmegaZXProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

OmegaZXProjectile* CreateOmegaZXProjKind0(Entity* parent, Coords32* c, u8 n) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = KIND_EXCEED_BUSTER_SHOT, p->work[1] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = parent;
  }
  return p;
}

Projectile* CreateOmegaZXProj(Entity* parent, Coords32* c, u8 n) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = parent;
  }
  return (Projectile*)p;
}

Projectile* CreateOmegaZXSparkChaser(Entity* parent, Coords32* c) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = KIND_SPARK_CHASER;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = parent;
  }
  return (Projectile*)p;
}

OmegaZXProjectile* CreateOmegaZXSpark(Entity* parent, Coords32* c, u8 n) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = KIND_SPARK, p->work[1] = n;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = parent;
  }
  return p;
}

OmegaZXProjectile* CreateOmegaZXTripleLaser(Entity* parent, Coords32* c, MotionID m, u8 head) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = KIND_TRIPLE_LASER;
    p->work[1] = head;
    p->unk_bc = m;
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->owner = parent;
  }
  return p;
}

static OmegaZXProjectile* CreateOmegaZXProjKind7(Entity* parent, Coords32* c) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = KIND_TRIPLE_LASER_IMPACT;
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->owner = parent;
  }
  return p;
}

OmegaZXProjectile* CreateOmegaZXProjKind8(Entity* parent) {
  OmegaZXProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_41);
    p->work[0] = KIND_EXCEED_BUSTER_NEO_HITBOX;
    p->owner = parent;
  }
  return p;
}

static void OmegaZXProj_Init(OmegaZXProjectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = p->work[0], p->mode[2] = 0, p->mode[3] = 0;
  p->work[2] = 255;
  OmegaZXProj_Update(p);
}

static void OmegaZXProj_Update(OmegaZXProjectile* p) { (sOmegaZXProjUpdates[p->mode[1]])(p); }

static void OmegaZXProj_Die(OmegaZXProjectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// エクシードバスターの弾, 左へまっすぐ飛び, 120 フレームで煙を出して消える
void OmegaZXProj_ExceedBusterShot(OmegaZXProjectile* p) {
  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      INIT_BODY(p, &sOmegaZXProjHitboxDefs[17], 2, NULL);
      SetSpriteAnimation(p, MOTION(CM184_OMEGA_ZX_EXCEED_BUSTER, 0));
      VELOCITY(p)->y = 0;
      VELOCITY(p)->x = -PIXEL(5);
      p->work[2] = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// バインディングボールの光, Omega に重なって付き, 2 段目では点滅しながら消えていく
static void OmegaZXProj_UpdateKind1(OmegaZXProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      p->renderPrio = 17;
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM185_OMEGA_ZX_BINDING_BALL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      UpdateSpriteAnimation(p);
      if (p->owner->mode[1] != 5) {
        p->flags &= ~DISPLAY;
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 2: {
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      UpdateSpriteAnimation(p);
      if (p->work[2]-- & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void OmegaZXProj_UpdateKind2(OmegaZXProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM185_OMEGA_ZX_BINDING_BALL, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2]++ & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// バインディングボール, ゼロへ向かって飛び, 捕まえたらゼロを連れて撃った場所へ戻り, 外れたら点滅して消える
// 残差は case 2 の差 dx/dy を作ってから別のレジスタへ写す 2 命令と, それに伴うレジスタの入れ替えだけ (10 hunk, 命令数 -1)
// 試済: 差と速さを同じ変数にする, 条件の向き, 未: 差を比較の中で作る書き方
NON_MATCH void OmegaZXProj_BindingBall(OmegaZXProjectile* p) {
#ifdef NONMATCHING_C
  if ((p->mode[2] < 10) && (p->owner->mode[0] >= ENTITY_DIE)) {
    p->mode[2] = 10;
  }
  switch (p->mode[2]) {
    case 0: {
      Entity* q;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      INIT_BODY(p, &sOmegaZXProjHitboxDefs[18], 2, NULL);
      p->renderPrio = 17;
      SetSpriteAnimation(p, MOTION(CM185_OMEGA_ZX_BINDING_BALL, 1));
      CreateOmegaZXProj((Entity*)p, &p->pos, KIND_BINDING_BALL_GLOW);
      PlaySound(SE_OMEGA_ZX_BINDING_BALL);
      q = p->owner;
      p->pos.x = UNK_COORD(p)->x = q->pos.x + p->pos.x;
      p->pos.y = UNK_COORD(p)->y = q->pos.y + p->pos.y;
      p->work[2] = 255;
      p->work[3] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        Coords32 v;
        s32 y;
        v.x = pZero2->pos.x - p->pos.x;
        y = p->pos.y + PIXEL(5);
        v.y = pZero2->pos.y - y;
        if ((v.x != 0) || (v.y != 0)) {
          u16 len = Sqrt(v.x * v.x + v.y * v.y);
          v.x = (v.x << 8) / len;
          v.y = (v.y << 8) / len;
        } else {
          v.x = 256;
          v.y = 256;
        }
        VELOCITY(p)->x = Q8_MUL_FLOOR(v.x, Q8(1.25));
        VELOCITY(p)->y = (((v.y < 0) ? v.y * 3 : v.y * 5) << 6) >> 8;
        p->work[3] = 24;
      }
      if (!(pZero2->flags & DISPLAY)) {
        p->work[3] = 24;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_BINDING) {
        p->mode[2]++;
      } else if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2] = 10;
      }
      break;
    }
    case 2: {
      s32 len = 0;
      s32 dx = UNK_COORD(p)->x - p->pos.x;
      s32 dy = UNK_COORD(p)->y - p->pos.y;
      s32 vx, vy;
      if ((dx != 0) || (dy != 0)) {
        len = Sqrt(dx * dx + dy * dy);
        vx = dx * 256 / len;
        vy = dy * 256 / len;
      } else {
        vx = 256;
        vy = 0;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(vx, Q8(1));
      VELOCITY(p)->y = Q8_MUL_FLOOR(vy, Q8(1));
      UNK_COORD(p)->x = len;
      UNK_COORD(p)->y = 256;
      (p->offset).x = pZero2->pos.x - p->pos.x;
      (p->offset).y = pZero2->pos.y - p->pos.y;
      Hitbox_SetDefs(&p->body, &sOmegaZXProjHitboxDefs[19]);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y < CAM->pos.y + PIXEL(40) - 1) {
        (p->offset).x += Q8_MUL_FLOOR(-(p->offset).x, Q8(0.063));
        (p->offset).y += Q8_MUL_FLOOR(PIXEL(16) - (p->offset).y, Q8(0.063));
        pZero2->pos.x = p->pos.x + (p->offset).x;
        pZero2->pos.y = p->pos.y + (p->offset).y;
      } else {
        pZero2->pos.x = p->pos.x + (p->offset).x;
        pZero2->pos.y = p->pos.y + (p->offset).y;
      }
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->x -= UNK_COORD(p)->y;
      if (UNK_COORD(p)->x <= 0) {
        Hitbox_SetDefs(&p->body, &sOmegaZXProjHitboxDefs[20]);
        p->mode[2]++;
      }
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        if (!((p->body).status & BODY_STATUS_BINDING)) {
          p->mode[2] = 15;
        }
      }
      break;
    }
    case 4: {
      (p->offset).x += Q8_MUL_FLOOR(-(p->offset).x, Q8(0.063));
      (p->offset).y += Q8_MUL_FLOOR(PIXEL(16) - (p->offset).y, Q8(0.063));
      pZero2->pos.x = p->pos.x + (p->offset).x;
      pZero2->pos.y = p->pos.y + (p->offset).y;
      UpdateSpriteAnimation(p);
      if (!((p->body).status & BODY_STATUS_BINDING)) {
        p->mode[2] = 15;
      }
      break;
    }
    case 10: {
      p->work[2] = 26;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_BINDING) {
        p->mode[2] = 2;
      } else if (Camera_GetDistance(CAM, &p->pos) != 0) {
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
    case 15: {
      EXIT_BODY(p);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 16: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/OmegaZXProj_BindingBall.inc");
#endif
}

// スパークチェイサー, ゼロへ向かって床や壁を這い, 進んだ距離ごとに火花を置く, 斬られると少し跳ねる
// 残差は case 1 のレジスタ割当 (速さの 0 と 1 の定数, x と差の入れ替え) と case 3 の床の比較のレジスタ (25 hunk, 命令数 -1)
// 試済: abs の書き分け, 差を局所変数に, 床の値を局所変数に, 比較の左右入れ替え, 未: case 1 の局所変数の宣言の位置
NON_MATCH void OmegaZXProj_SparkChaser(OmegaZXProjectile* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      INIT_BODY(p, &sOmegaZXProjHitboxDefs[22], 2, NULL);
      p->renderPrio = 7;
      SetSpriteAnimation(p, MOTION(CM186_OMEGA_ZX_SPARK_CHASER, 0));
      PlaySound(SE_OMEGA_ZX_SPARK_CHASER);
      UNK_COORD(p)->x = 0;
      VELOCITY(p)->x = -PIXEL(3);
      p->work[2] = 255;
      p->work[3] = 0;
      p->work[1] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 speed = 0;
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_WHITE) {
        p->mode[2] = 10;
        break;
      }
      if (!(pZero2->flags & DISPLAY)) {
        p->mode[3] = 0;
        p->mode[2]++;
      } else {
        s32 x = p->pos.x;
        s32 dx = x - pZero2->pos.x;
        if (((dx > 0) ? (dx > PIXEL(16)) : (pZero2->pos.x - x > PIXEL(16))) && (p->work[3] == 0)) {
          if (x > pZero2->pos.x) {
            s32 push;
            p->pos.x = x - PIXEL(3);
            push = Collision_PushOutRight(x - PIXEL(11), p->pos.y);
            if (push != 0) {
              p->pos.x += push;
              p->mode[2]++;
              p->mode[3] = 1;
            }
          } else {
            p->pos.x = x + PIXEL(3);
          }
          speed = PIXEL(3);
          UNK_COORD(p)->y = 0;
        } else {
          s32 y, dy;
          p->work[3] = 1;
          y = p->pos.y;
          p->pos.y = y + PIXEL(2);
          dy = Collision_PushOutUp(x, y + PIXEL(10));
          if (dy != 0) {
            p->pos.y += dy;
            p->mode[3] = 0;
            p->mode[2]++;
          } else {
            UNK_COORD(p)->y += PIXEL(2);
            if (UNK_COORD(p)->y > 0x2FFF) {
              p->work[3] = 0;
            }
          }
          speed = PIXEL(2);
        }
        VELOCITY(p)->x = speed;
      }
      UNK_COORD(p)->x += VELOCITY(p)->x;
      if (UNK_COORD(p)->x > 0xEFF) {
        CreateOmegaZXSpark((Entity*)p, &p->pos, p->work[1]);
        UNK_COORD(p)->x = 0;
        p->work[1]++;
      }
      break;
    }
    case 2: {
      if (pZero2->flags & DISPLAY) {
        if (p->pos.x > pZero2->pos.x) {
          VELOCITY(p)->x = -PIXEL(3);
        } else {
          VELOCITY(p)->x = PIXEL(3);
        }
      }
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 speed = 0;
      UpdateSpriteAnimation(p);
      if (!(pZero2->flags & DISPLAY)) {
        p->pos.x += VELOCITY(p)->x;
        speed = PIXEL(3);
      } else if (VELOCITY(p)->x < 0) {
        s32 dx;
        p->pos.x += VELOCITY(p)->x;
        dx = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
        if (dx == 0) {
          speed = PIXEL(3);
        } else {
          p->pos.x += dx;
          p->pos.y += PIXEL(2);
          speed = PIXEL(2);
        }
      } else if (p->mode[3] == 0) {
        s32 floor;
        p->pos.x += VELOCITY(p)->x;
        floor = Collision_FindFloorY(p->pos.x - PIXEL(8), p->pos.y);
        if (floor != p->pos.y + PIXEL(8)) {
          p->mode[3]++;
        }
        speed = PIXEL(3);
      } else if (p->mode[3] == 1) {
        p->pos.y += PIXEL(2);
        speed = PIXEL(2);
      }
      if (Camera_GetDistance(CAM, &p->pos) != 0) {
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          p->mode[2]++;
        }
      }
      UNK_COORD(p)->x += speed;
      if (UNK_COORD(p)->x > 0xEFF) {
        CreateOmegaZXSpark((Entity*)p, &p->pos, p->work[1]);
        UNK_COORD(p)->x = 0;
        p->work[1]++;
      }
      break;
    }
    case 4: {
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      break;
    }
    case 10: {
      UNK_COORD(p)->y = p->pos.y + PIXEL(16);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      s32 dy, y;
      y = p->pos.y - PIXEL(4);
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - y, Q8(0.094));
      if (p->pos.y > UNK_COORD(p)->y) {
        p->mode[2] = 1;
      }
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(8));
      if (dy != 0) {
        p->pos.y += dy;
        p->mode[2] = 2;
      }
      UNK_COORD(p)->x += PIXEL(3);
      if (UNK_COORD(p)->x > 0xFFF) {
        CreateOmegaZXSpark((Entity*)p, &p->pos, p->work[1]);
        UNK_COORD(p)->x = 0;
        p->work[1]++;
      }
      break;
    }
    case 20: {
      EXIT_BODY(p);
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(CM186_OMEGA_ZX_SPARK_CHASER, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/OmegaZXProj_SparkChaser.inc");
#endif
}

// スパークチェイサーの火花, 置いた場所で光り, 同じ番目の火花が次に来るか Omega が倒れたら消える
static void OmegaZXProj_Spark(OmegaZXProjectile* p) {
  if (p->mode[2] < 10) {
    if ((p->owner->mode[0] >= ENTITY_DIE) || ((p->work[1] % 6) == (p->owner->work[1] % 6))) {
      p->mode[2] = 10;
    }
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      INIT_BODY(p, &sOmegaZXProjHitboxDefs[24], 2, NULL);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM186_OMEGA_ZX_SPARK_CHASER, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
    case 10: {
      EXIT_BODY(p);
      SetSpriteAnimation(p, MOTION(CM186_OMEGA_ZX_SPARK_CHASER, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// トリプルレーザー, 溜めてから 3 方向へ撃ち, ゼロが見えていればウィンドウで画面にレーザーの帯を描く
// 残差は case 2 の窓の計算の並びと, TripleLaserWindow へ書くたびに link を読み直さないこと (36 hunk, 命令数 -7)
// 試済: 画面座標を a - (vy - PIXEL(80)) の形に, 未: TripleLaserWindow の型 (読み直しを起こす型), k と x の局所変数の割当
NON_MATCH void OmegaZXProj_TripleLaser(OmegaZXProjectile* p) {
#ifdef NONMATCHING_C
  if ((p->mode[2] < 10) && (p->owner->mode[0] >= ENTITY_DIE)) {
    p->mode[2] = 10;
  }
  if (!(pZero2->flags & DISPLAY) && (p->mode[2] < 20)) {
    p->mode[2] = 20;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, p->unk_bc);
      p->work[2] = 36;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      s32 k = 0;
      Coords32 c;
      Camera* cam;
      s32 vy, y, dy, left, x0, bottom, top, h;
      c = p->pos;
      c.x = UNK_COORD(p->owner)->x;
      if (p->work[1] == 0) {
        c.x -= PIXEL(68);
        VELOCITY(p)->x = -19;
        VELOCITY(p)->y = -23;
        k = 2;
      } else if (p->work[1] == 1) {
        c.x -= PIXEL(116);
        VELOCITY(p)->x = -3;
        VELOCITY(p)->y = -34;
        k = 3;
      } else if (p->work[1] == 2) {
        c.x -= PIXEL(164);
        VELOCITY(p)->x = 35;
        VELOCITY(p)->y = -45;
        k = 4;
      }
      VELOCITY(p)->x <<= 8;
      VELOCITY(p)->y <<= 8;
      CreateOmegaZXProjKind7((Entity*)p, &c);
      SetSpriteAnimation(p, p->unk_bc + 1);
      PlaySound(SE_OMEGA_ZX_LASER);
      if (pZero2->flags & DISPLAY) {
        p->link = (Entity*)CreateTripleLaserWindow(p->owner);
        if (p->link != NULL) {
          p->link->link = (Entity*)p;
        }
        gWindowRegBuffer.winin[2] = (gWindowRegBuffer.winin[2] & 0xE1) | 0x1F;
        gPaletteManager.buf[0] = 0xFFFF;
        gWindowRegBuffer.winH.half[1] = 0;
        gWindowRegBuffer.winV.half[1] = 0;
      }
      cam = CAM;
      vy = cam->pos.y;
      c.y = vy + PIXEL(64) - 1;
      (*UNK_COORD(p)) = c;
      dy = VELOCITY(p)->y;
      y = p->pos.y;
      if (pZero2->flags & DISPLAY) {
        gWindowRegBuffer.winV.half[1] = (((UNK_COORD(p)->y - (vy - PIXEL(80))) >> 8) & 0xFF) | (((y - (vy - PIXEL(80)) + dy) >> 8) << 8);
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
      }
      x0 = p->pos.x - (cam->pos.x + PIXEL(120) - 1) + VELOCITY(p)->x;
      left = (x0 >> 8) - 16;
      u32_020302dc = left;
      PTR_020302c4 = left;
      u32_020302d4 = left;
      u32_020302cc = 0;
      x0 -= UNK_COORD(p)->x - (cam->pos.x + PIXEL(120) - 1);
      s32_020302e4 = x0 + k * 256;
      x0 -= k * 256;
      s32_020302c8 = x0;
      bottom = (UNK_COORD(p)->y - (cam->pos.y - PIXEL(80))) >> 8;
      top = (y - (cam->pos.y - PIXEL(80)) + dy) >> 8;
      h = bottom - top;
      s32_020302e4 = s32_020302e4 / h;
      s32_020302c8 = x0 / h;
      u32_020302d0 = top;
      u32_020302d8 = bottom;
      if (p->link != NULL) {
        ((TripleLaserWindow*)p->link)->u.laser.left = left;
        ((TripleLaserWindow*)p->link)->u.laser.top = top;
        ((TripleLaserWindow*)p->link)->u.laser.unk_7c = PTR_020302c0;
        ((TripleLaserWindow*)p->link)->u.laser.bottom = bottom;
        VELOCITY(p->link)->x = s32_020302e4;
        UNK_COORD(p->link)->x = s32_020302c8;
      }
      p->work[2] = 20;
      p->mode[2]++;
      break;
    }
    case 3: {
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      if (pZero2->flags & DISPLAY) {
        gPaletteManager.buf[0] = 0xFFFF;
        if (p->work[2] & 1) {
          gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        } else {
          gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
          gWindowRegBuffer.winin[1] = 1;
        }
      }
      if (p->link != NULL) {
        ((TripleLaserWindow*)p->link)->u.laser.left = u32_020302dc;
        ((TripleLaserWindow*)p->link)->u.laser.top = u32_020302d0;
        ((TripleLaserWindow*)p->link)->u.laser.unk_7c = PTR_020302c0;
        ((TripleLaserWindow*)p->link)->u.laser.bottom = u32_020302d8;
        VELOCITY(p->link)->x = s32_020302e4;
        UNK_COORD(p->link)->x = s32_020302c8;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10:
    case 20: {
      gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
#else
  INCFUNC("asm/func/OmegaZXProj_TripleLaser.inc");
#endif
}

static void OmegaZXProj_UpdateKind7(OmegaZXProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      INIT_BODY(p, &sOmegaZXProjHitboxDefs[25], 2, NULL);
      p->flags |= FLIPABLE;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 6));
      p->work[2] = 20;
      p->pos.y = CAM->pos.y + PIXEL(64) - 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// X が撃つ光線の当たり判定, ゼロと同じ横位置に付き, 光線の太さに合わせて当たり判定を替える
static void OmegaZXProj_UpdateKind8(OmegaZXProjectile* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->owner->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      INIT_BODY(p, &sOmegaZXProjHitboxDefs[0], 1, NULL);
      p->flags |= FLIPABLE;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      OmegaZX_X* x = (OmegaZX_X*)p->link;
      s32 n;
      p->pos = x->pos;
      p->pos.x = pZero2->pos.x;
      n = x->beamWidth >> 9;
      Hitbox_SetDefs(&p->body, &sOmegaZXProjHitboxDefs[16 - n]);
      if (p->link->mode[2] > 9) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

void OmegaZXProj_ExceedBusterShot(OmegaZXProjectile*);
static void OmegaZXProj_UpdateKind1(OmegaZXProjectile*);
static void OmegaZXProj_UpdateKind2(OmegaZXProjectile*);
void OmegaZXProj_BindingBall(OmegaZXProjectile*);
void OmegaZXProj_SparkChaser(OmegaZXProjectile*);
static void OmegaZXProj_Spark(OmegaZXProjectile*);
void OmegaZXProj_TripleLaser(OmegaZXProjectile*);
static void OmegaZXProj_UpdateKind7(OmegaZXProjectile*);
static void OmegaZXProj_UpdateKind8(OmegaZXProjectile*);

static const OmegaZXProjectileFunc sOmegaZXProjUpdates[9] = {
    [KIND_EXCEED_BUSTER_SHOT] = OmegaZXProj_ExceedBusterShot,
    [KIND_BINDING_BALL_CHARGE] = OmegaZXProj_UpdateKind1,
    [KIND_BINDING_BALL_GLOW] = OmegaZXProj_UpdateKind2,
    [KIND_BINDING_BALL] = OmegaZXProj_BindingBall,
    [KIND_SPARK_CHASER] = OmegaZXProj_SparkChaser,
    [KIND_SPARK] = OmegaZXProj_Spark,
    [KIND_TRIPLE_LASER] = OmegaZXProj_TripleLaser,
    [KIND_TRIPLE_LASER_IMPACT] = OmegaZXProj_UpdateKind7,
    [KIND_EXCEED_BUSTER_NEO_HITBOX] = OmegaZXProj_UpdateKind8,
};

static const HitboxDef sOmegaZXProjHitboxDefs[26] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(30)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(6)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(4)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(2)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(1)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(34), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 255,
     bindFlags : 0x21,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(30)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 255,
     bindFlags : 0x21,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(48), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     bindFlags : 0x21,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(48), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(35), -PIXEL(86), PIXEL(40), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(50), PIXEL(27)},
     },
};  // 0x0836D48C
