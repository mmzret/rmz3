#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "random.h"
#include "score.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/broken_part.h"
#include "world.h"

void CreateGyroCannonDebris(Coords32* c, bool8 xflip, u8 kind);
void CreateProjectile8(s32 x, s32 y);

typedef struct GyroCannon {
  HITBOX_ENTITY_HDR;
  struct {
    Entity* elfx;    // 0xB4
    s32 init_y;      // 0xB8
    bool8 is_right;  // 0xBC
    bool8 killed;    // 0xBD, 本体が倒された (GyroCannon_DieBody を通った) か
    bool8 recoiled;  // 0xBE, リコイルロッドで飛ばされたか, 倒れたときは斬られた姿にならず爆発だけする
    bool8 landed;    // 0xBF, プロペラを失って床に降りたか
    u32 unk_c0;      // 0xC0
  } props;           // props (16bytes, offset: 0xB4..)
} GyroCannon;
static_assert(sizeof(GyroCannon) == sizeof(Enemy));

typedef void (*GyroCannonFunc)(GyroCannon*);

void GyroCannon_Mode1(GyroCannon* p);
static const GyroCannonFunc sGyroCannonUpdates[10];
static const GyroCannonFunc sGyroCannonDeads[3];
static const HitboxDef sGyroCannonHitboxDefs[];
static const Coords32 sGyroCannonElementCoord;
const BrokenPartDef gGyroCannonBrokenParts[4];

static void GyroCannon_Init(GyroCannon* p);
static void GyroCannon_Update(GyroCannon* p);
static void GyroCannon_Die(GyroCannon* p);

const EnemyRoutine gGyroCannonRoutine = {
    [ENTITY_INIT] = (void*)GyroCannon_Init,
    [ENTITY_UPDATE] = (void*)GyroCannon_Update,
    [ENTITY_DIE] = (void*)GyroCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static GyroCannon* CreateGyroCannon(Entity* q, bool8 isPropeller, u8 r2) {
  GyroCannon* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_GYRO_CANNON);
    p->owner = q;
    p->work[0] = isPropeller, p->work[1] = r2;
  }
  return p;
}

static void initGyroCannonMainBody(GyroCannon* p);
static void initGyroCannonPropeller(GyroCannon* p);

static void GyroCannon_Init(GyroCannon* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] != 0) {  // propeller
    initGyroCannonPropeller(p);
  } else {
    initGyroCannonMainBody(p);
  }
  GyroCannon_Update(p);
}

void GyroCannon_UpdatePropeller(GyroCannon* p);
static void GyroCannon_UpdateBody(GyroCannon* p);

static void GyroCannon_Update(GyroCannon* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] != 0) {
    GyroCannon_UpdatePropeller(p);  // propeller
  } else {
    GyroCannon_UpdateBody(p);
  }
}

void GyroCannon_DiePropeller(GyroCannon* p);
void GyroCannon_DieBody(GyroCannon* p);

static void GyroCannon_Die(GyroCannon* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] != 0) {
    GyroCannon_DiePropeller(p);  // propeller
  } else {
    GyroCannon_DieBody(p);
  }
}

static void GyroCannon_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

// 0x0806D0A8
static void initGyroCannonMainBody(GyroCannon* p) {
  SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
  UpdateSpriteAnimation(p);
  if (FLAG(gSystemSaveData.flags, MOD_GYRO_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sGyroCannonHitboxDefs, 20, NULL);
  } else {
    INIT_BODY(p, sGyroCannonHitboxDefs, 16, NULL);
  }
  HitboxBody_SetOnHit(GyroCannon_OnHit, &p->body);
  p->link = (Entity*)CreateGyroCannon((Entity*)p, TRUE, 0);
  (&p->props)->killed = 0;
  (&p->props)->init_y = p->pos.y;
  (&p->props)->recoiled = 0, (&p->props)->landed = 0;
  VELOCITY(p)->y = 0;
  p->work[3] = 0;
  (&p->props)->elfx = NULL;
  p->mode[1] = 2;
}

static void initGyroCannonPropeller(GyroCannon* p) {
  SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 6));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sGyroCannonHitboxDefs[2], 6, NULL);
  SET_FACING(p, FALSE);
  (p->props).elfx = NULL;
}

// 本体: ステージの外で消え, リコイルロッドで突かれたら mode 1, 倒されたら ENTITY_DIE, 属性攻撃を受けたら mode 8, プロペラを失って空中にいれば落ちる (mode 0)
static void GyroCannon_UpdateBody(GyroCannon* p) {
  if (IsOutOfStage(p->pos.x, p->pos.y - PIXEL(24))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->mode[1] != 1) {
    if (p->link != NULL && p->link->mode[0] > ENTITY_UPDATE) p->link = NULL;
  }
  if (p->mode[1] != 1) {
    if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
      p->mode[1] = 1, p->mode[2] = 0;
    }
  }
  if (p->mode[1] == 1) {
    GyroCannon_Mode1(p);
    return;
  }
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    GyroCannon_Die(p);
    return;
  }
  if (p->mode[1] != 8 && ((p->body).status & BODY_STATUS_WHITE) && (&p->props)->elfx == NULL) {
    (&p->props)->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sGyroCannonElementCoord);
    if ((&p->props)->elfx != NULL) p->mode[1] = 8, p->mode[2] = 0;
  }
  if ((&p->props)->elfx != NULL) {
    (sGyroCannonUpdates[p->mode[1]])(p);
    Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[1]);
    return;
  }
  Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[0]);
  if (IsFrozen(p)) return;
  if (!(&p->props)->landed && p->mode[1] != 0 && p->link == NULL) {
    p->mode[1] = 0, p->mode[2] = 0;
  }
  (sGyroCannonUpdates[p->mode[1]])(p);
  UpdateSpriteAnimation(p);
}

// プロペラが本体に付いて回り, 本体が倒されたら 64 フレーム上へ飛んでいってから倒れ, 本体が消えたら一緒に消える
void GyroCannon_UpdatePropeller(GyroCannon* p) {
  GyroCannon* body = (GyroCannon*)p->owner;
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    GyroCannon_Die(p);
    return;
  }
  if (p->mode[1] == 0) {
    if (body->mode[1] != 8) {
      Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[2]);
      if (!IsFrozen(body)) UpdateSpriteAnimation(p);
    } else {
      Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[3]);
    }
    p->pos.x = body->pos.x;
    p->pos.y = body->pos.y;
    if (body->mode[0] > ENTITY_UPDATE) {
      if ((&body->props)->killed == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      p->work[2] = 64;
      p->mode[1]++;
    }
    if (IsOutOfStage(body->pos.x, body->pos.y - PIXEL(24))) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  } else {
    UpdateSpriteAnimation(p);
    p->pos.y -= PIXEL(2);
    if (p->work[2]-- == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y - PIXEL(12))) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      GyroCannon_Die(p);
    }
  }
}

// 本体が倒されたとき, 斬られたかどうか, プロペラや床が残っているかで倒れ方を選ぶ
void GyroCannon_DieBody(GyroCannon* p) {
  if (p->mode[2] == 0) {
    if ((&p->props)->recoiled) {
      p->mode[1] = 0;
    } else if ((p->body).status & BODY_STATUS_SLASHED) {
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(20);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), (&p->props)->is_right);
      if (p->link != NULL) {
        p->mode[1] = 1;
      } else if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(11))) {
        p->mode[1] = 2;
      } else {
        p->mode[1] = 0;
      }
    } else {
      p->mode[1] = 0;
    }
    EXIT_BODY(p);
    (&p->props)->killed = 1;
    p->mode[2]++;
  }
  (sGyroCannonDeads[p->mode[1]])(p);
}

// プロペラが倒されたとき, 煙を出し, 空中なら破片を 4 つ散らして消える
void GyroCannon_DiePropeller(GyroCannon* p) {
  Coords32 c;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(18);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
  if (!Collision_GetAttrAt(c.x, c.y)) {
    CreateBrokenPart(&c, &gGyroCannonBrokenParts[0], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&c, &gGyroCannonBrokenParts[0], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&c, &gGyroCannonBrokenParts[1], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&c, &gGyroCannonBrokenParts[1], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
  }
  PlaySound(SE_ENEMY_EXPLODE);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 落ちて床に着いたら床から 10px 上に止まり, mode 7 に移る
void GyroCannon_Mode0(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
    VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(10))) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(10);
    p->mode[1] = 7, p->mode[2] = 0;
    (&p->props)->landed = 1;
  }
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 地形に当たったら倒れる
void GyroCannon_Mode1(GyroCannon* p) {
  if (p->mode[2] == 0) {
    s32 dx, dy, len;
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
    VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
    VELOCITY(p)->y = dy = p->pos.y - pZero2->pos.y - PIXEL(24);
    len = (dx >> 8) * (dx >> 8);
    len += (dy >> 8) * (dy >> 8);
    len = Sqrt(len);
    if (len != 0) {
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = VELOCITY(p)->x / len;
      VELOCITY(p)->y = VELOCITY(p)->y / len;
      VELOCITY(p)->x *= 6;
      VELOCITY(p)->y *= 6;
    } else {
      if (pZero2->flags & X_FLIP) {
        VELOCITY(p)->x = PIXEL(6);
      } else {
        VELOCITY(p)->x = -PIXEL(6);
      }
      VELOCITY(p)->y = 0;
    }
    if (VELOCITY(p)->x > 0) {
      SET_FACING(p, FALSE);
    } else {
      SET_FACING(p, TRUE);
    }
    (&p->props)->recoiled = 1;
    Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[4]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y) || Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y - PIXEL(24))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    GyroCannon_Die(p);
  }
}

// ゼロの方を向いて上下に揺れながら 120 フレーム浮かび, レモンを撃つ (mode 3) か爆弾を落とす (mode 5)
void GyroCannon_Mode2(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
    p->work[2] = 120;
    p->mode[2]++;
  }
  SET_FACING(p, p->pos.x < pZero2->pos.x);
  p->pos.y = (&p->props)->init_y + SIN(p->work[3]) * 32;
  p->work[3]++;
  if (p->work[2]-- == 0) {
    if ((RANDOM(gRng) & 15) < 10) {
      p->mode[1] = 3;
    } else {
      p->mode[1] = 5;
    }
    p->mode[2] = 0;
  }
}

// 前へレモンを 2 発撃って 48 フレーム待つ, プロペラが無く床に着いていれば mode 0, 待ち終わったらプロペラがあれば mode 4, 無ければ mode 7 に移る
void GyroCannon_Mode3(GyroCannon* p) {
  if (p->mode[2] == 0) {
    Coords32 c;
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 3));
    c.y = p->pos.y + PIXEL(8);
    if (p->flags & X_FLIP) {
      c.x = p->pos.x + PIXEL(16);
      CreateLemon(&c, PIXEL(1.5), 0x90);
      c.y = p->pos.y - PIXEL(5);
      CreateLemon(&c, PIXEL(1.5), 0x70);
    } else {
      c.x = p->pos.x - PIXEL(16);
      CreateLemon(&c, PIXEL(1.5), 0xEF);
      c.y = p->pos.y - PIXEL(5);
      CreateLemon(&c, PIXEL(1.5), 0x10);
    }
    PlaySound(SE_ENEMY_SHOT);
    p->work[2] = 48;
    p->mode[2]++;
  }
  if (p->link == NULL && Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(10))) {
    p->mode[1] = 0, p->mode[2] = 0;
  } else if (p->work[2]-- == 0) {
    if (p->link != NULL) {
      p->mode[1] = 4, p->mode[2] = 0;
    } else {
      p->mode[1] = 7, p->mode[2] = 0;
    }
  }
}

// 8 フレーム待って mode 2 に戻る
void GyroCannon_Mode4(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
    p->work[2] = 8;
    p->mode[2]++;
  }
  if (p->work[2]-- == 0) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 8 フレーム構えてから真下へ爆弾を落とし, mode 6 に移る
void GyroCannon_Mode5(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 4));
    p->work[2] = 8;
    p->mode[2]++;
  }
  if (p->work[2]-- == 0) {
    CreateProjectile8(p->pos.x, p->pos.y + PIXEL(12));
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// 爆弾を落としたあと 8 フレーム待って mode 2 に戻る
void GyroCannon_Mode6(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 5));
    p->work[2] = 8;
    p->mode[2]++;
  }
  if (p->work[2]-- == 0) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 床に降りて 120 フレーム止まり, 床が無くなれば mode 0, 時間がたてば mode 3 に移る
void GyroCannon_Mode7(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
    p->work[2] = 120;
    p->mode[2]++;
  }
  (&p->props)->landed = 1;
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(11))) {
    p->mode[1] = 0, p->mode[2] = 0;
  } else if (p->work[2]-- == 0) {
    p->mode[1] = 3, p->mode[2] = 0;
  }
}

// 属性エフェクトが付いている間は落ち, エフェクトが消えたらプロペラが残っていれば mode 9 で浮かび直し, 無ければ mode 0 で落ちる
void GyroCannon_Mode8(GyroCannon* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 0));
    Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[1]);
    VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(10))) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(10);
  }
  if (Element_IsEffectDone((&p->props)->elfx)) {
    (&p->props)->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sGyroCannonHitboxDefs[0]);
    if (p->link != NULL) {
      p->mode[1] = 9, p->mode[2] = 0;
    } else {
      p->mode[1] = 0, p->mode[2] = 1;
    }
  }
}

// 上がって置かれた高さまで戻ったら mode 2 に移る
void GyroCannon_Mode9(GyroCannon* p) {
  UpdateSpriteAnimation(p);
  p->pos.y -= PIXEL(2);
  if (p->pos.y < (&p->props)->init_y) {
    p->pos.y = (&p->props)->init_y;
    p->mode[1] = 2, p->mode[2] = 0;
    p->work[3] = 127;
  }
}

// 本体が斬られずに倒れたとき, 破片と煙を出してアイテム, スコア, ディスクの判定をして消える
void GyroCannon_Death0(GyroCannon* p) {
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[2], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[2], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[3], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
  CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[3], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  if (p->flags & X_FLIP) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  } else {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  }
  p->flags &= ~DISPLAY;
  PlaySound(SE_ENEMY_EXPLODE);
  TryDropItem(4, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 本体が斬られてプロペラが残っているとき, 斬られた姿でプロペラと一緒に昇っていき, プロペラが消えたら破片と煙を出して消える
void GyroCannon_Death1(GyroCannon* p) {
  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 7));
    CreateGyroCannonDebris(&p->pos, (p->flags & X_FLIP) != 0, 1);
    p->pos = p->link->pos;
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
  if (p->link != NULL) {
    if (p->link->mode[0] > ENTITY_UPDATE) {
      p->link = NULL;
    } else {
      p->pos.y = (p->link->pos).y - PIXEL(2);
    }
  }
  if (p->link == NULL) {
    CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[2], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[3], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    if (p->flags & X_FLIP) {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    } else {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    }
    TryDropItem(4, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

// 本体が斬られて床にいるとき, 斬られた姿で 48 フレーム置かれてから破片と煙を出して消える
static void GyroCannon_Death2(GyroCannon* p) {
  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(OM023_GYRO_CANNON, 8));
    CreateGyroCannonDebris(&p->pos, (p->flags & X_FLIP) != 0, 0);
    p->work[2] = 48;
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
  if (p->work[2]-- == 0) {
    CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[2], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&p->pos, &gGyroCannonBrokenParts[3], 0, (&p->props)->is_right | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    if (p->flags & X_FLIP) {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    } else {
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    }
    TryDropItem(4, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

// 0x0806DF10
static void GyroCannon_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_WHITE) {
    Entity* q = (Entity*)body->opponent->owner;
    GyroCannon* p = (GyroCannon*)body->owner;
    (&p->props)->is_right = q->pos.x > p->pos.x;
  }
}

void GyroCannon_Mode0(GyroCannon* p);
void GyroCannon_Mode1(GyroCannon* p);
void GyroCannon_Mode2(GyroCannon* p);
void GyroCannon_Mode3(GyroCannon* p);
void GyroCannon_Mode4(GyroCannon* p);
void GyroCannon_Mode5(GyroCannon* p);
void GyroCannon_Mode6(GyroCannon* p);
void GyroCannon_Mode7(GyroCannon* p);
void GyroCannon_Mode8(GyroCannon* p);
void GyroCannon_Mode9(GyroCannon* p);

static const GyroCannonFunc sGyroCannonUpdates[10] = {
    GyroCannon_Mode0,
    GyroCannon_Mode1,
    GyroCannon_Mode2,
    GyroCannon_Mode3,
    GyroCannon_Mode4,
    GyroCannon_Mode5,
    GyroCannon_Mode6,
    GyroCannon_Mode7,
    GyroCannon_Mode8,
    GyroCannon_Mode9,
};

void GyroCannon_Death0(GyroCannon* p);
void GyroCannon_Death1(GyroCannon* p);
static void GyroCannon_Death2(GyroCannon* p);

static const GyroCannonFunc sGyroCannonDeads[3] = {
    GyroCannon_Death0,
    GyroCannon_Death1,
    GyroCannon_Death2,
};

static const Coords32 sGyroCannonElementCoord = {PIXEL(0), PIXEL(0)};

static const HitboxDef sGyroCannonHitboxDefs[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(4), PIXEL(32), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(4), PIXEL(32), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(20), PIXEL(32), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(20), PIXEL(32), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(4), PIXEL(32), PIXEL(24)},
     },
};  // 0x083666A8

const BrokenPartDef gGyroCannonBrokenParts[4] = {
    {
     m : MOTION(OM023_GYRO_CANNON,     11),
     lifetime : 255,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(-4)},
     velocityRandMask : {0x3FF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(0), PIXEL(0)},
     },
    {
     m : MOTION(OM023_GYRO_CANNON,                                12),
     lifetime : 255,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(-3)},
     velocityRandMask : {0x1FF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(0), PIXEL(0)},
     },
    {
     m : MOTION(OM023_GYRO_CANNON,  13),
     lifetime : 255,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(-4)},
     velocityRandMask : {0x3FF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(0), PIXEL(0)},
     },
    {
     m : MOTION(OM023_GYRO_CANNON, 14),
     lifetime : 255,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(-3)},
     velocityRandMask : {0x1FF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(0), PIXEL(0)},
     },
};  // 0x08366720
