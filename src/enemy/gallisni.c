#include "camera.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

typedef struct Gallisni {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element Effect
  u8 summonWait;      // 0xB8, 親 (work[0] == 0) が子を呼んでから次に呼べるまでの残り, 0 のときだけ呼べる
  u8 unk_b9[11];      // 0xB9
} Gallisni;
static_assert(sizeof(Gallisni) == sizeof(Enemy));

typedef void (*GallisniFunc)(Gallisni*);

void Gallisni_Init(Gallisni* p);
void Gallisni_Update(Gallisni* p);
void Gallisni_Die(Gallisni* p);

const EnemyRoutine gGallisniRoutine = {
    [ENTITY_INIT] = (void*)Gallisni_Init,
    [ENTITY_UPDATE] = (void*)Gallisni_Update,
    [ENTITY_DIE] = (void*)Gallisni_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void Gallisni_WaitElement(Gallisni* p);
void nop_0808737c(Gallisni* p);
void Gallisni_CheckRecoil(Gallisni* p);

static const GallisniFunc sGallisniUpdates1[8] = {
    Gallisni_WaitElement,
    nop_0808737c,
    nop_0808737c,
    Gallisni_CheckRecoil,
    Gallisni_CheckRecoil,
    Gallisni_CheckRecoil,
    Gallisni_CheckRecoil,
    nop_0808737c,
};

void Gallisni_Mode0(Gallisni* p);
void Gallisni_Mode1(Gallisni* p);
void Gallisni_Mode2(Gallisni* p);
void Gallisni_Mode3(Gallisni* p);
void Gallisni_Mode4(Gallisni* p);
void Gallisni_Mode5(Gallisni* p);
void Gallisni_Mode6(Gallisni* p);
void Gallisni_Mode7(Gallisni* p);

static const GallisniFunc sGallisniUpdates2[8] = {
    Gallisni_Mode0,
    Gallisni_Mode1,
    Gallisni_Mode2,
    Gallisni_Mode3,
    Gallisni_Mode4,
    Gallisni_Mode5,
    Gallisni_Mode6,
    Gallisni_Mode7,
};

void Gallisni_Death0(Gallisni* p);
void Gallisni_Death1(Gallisni* p);
void Gallisni_Mode7(Gallisni* p);

static const GallisniFunc sGallisniDeads[3] = {
    Gallisni_Death0,
    Gallisni_Death1,
    Gallisni_Mode7,
};

static const HitboxDef sGallisniHitboxDefs[5] = {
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
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(30), PIXEL(14), PIXEL(58)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), PIXEL(0), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(2), PIXEL(0), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), PIXEL(0), PIXEL(26), PIXEL(26)},
     },
};

static const Coords32 sGallisniElementCoord = {PIXEL(0), PIXEL(0)};
static const u8 sGallisniInitModes[2] = {1, 3};

static const MotionID sGallisniMotions[4] = {
    MOTION(103, 8),
    MOTION(103, 9),
    MOTION(103, 10),
    MOTION(103, 6),
};

// 親が呼ぶ子のガリスニーを (x, y) に作る, corner は 0: 右上, 1: 左上, 2: 右下, 3: 左下
void CreateGallisni(s32 x, s32 y, u8 corner) {
  Gallisni* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_GALLISNI);
    p->work[0] = 1;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = corner;
  }
}

// 親 (センサー) が画面内でガリスニー以外に触れられたら, 画面の四隅の外から子を 4 体呼ぶ
static void Gallisni_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* q = body->opponent->owner;
  Gallisni* p = (Gallisni*)body->owner;
  if (!(q->kind == ENTITY_ENEMY && q->id == ENEMY_GALLISNI) && p->work[0] == 0 && (body->hitStatus & BODY_STATUS_HIT) && p->summonWait == 0) {
    if (Camera_GetDistance(CAM, &p->pos) < PIXEL(8)) {
      p->summonWait = 0xFF;
      CreateGallisni(CAM->pos.x + PIXEL(140) - 1, CAM->pos.y - PIXEL(100), 0);
      CreateGallisni(CAM->pos.x - PIXEL(140), CAM->pos.y - PIXEL(100), 1);
      CreateGallisni(CAM->pos.x + PIXEL(140) - 1, CAM->pos.y + PIXEL(100) - 1, 2);
      CreateGallisni(CAM->pos.x - PIXEL(140), CAM->pos.y + PIXEL(100) - 1, 3);
      PlaySound(SE_GALLISNI_ATK);
      p->mode[1] = 2, p->mode[2] = 0;
      p->work[2] = 64;
    }
  }
}

// 体力が尽きたら, 斬られたかリコイルロッドかで倒れ方を選んで ENTITY_DIE に移る
bool8 Gallisni_TryKill(Gallisni* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 2;
    } else {
      p->mode[1] = 0;
    }
    Gallisni_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止める (親は mode 1 に戻す), 凍っている間にリコイルロッドで突かれたら動きを戻す
bool8 Gallisni_UpdateFrozen(Gallisni* p) {
  if (p->mode[1] != 7 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          if (p->work[0] == 0) p->mode[1] = 1, p->mode[2] = 0;
          (sGallisniUpdates1[p->mode[1]])(p);
          (sGallisniUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
            p->mode[3] = 0;
            break;
          }
          return TRUE;
        }
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

// 攻撃を受けたら, リコイルロッドなら吹き飛び, そうでなければ属性エフェクトを付ける
void Gallisni_ApplyElementHit(Gallisni* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if (((p->body).status & BODY_STATUS_RECOILED)) {
      p->mode[1] = 7, p->mode[2] = 0;
    } else {
      p->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sGallisniElementCoord);
      if (p->elfx != NULL) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
    }
  }
}

// 親か子かで最初のモードを選び, 当たり判定を初期化して, 親は床に置いてから最初の更新をする
void Gallisni_Init(Gallisni* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGallisniInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sGallisniHitboxDefs, 6, Gallisni_OnHit);
  p->elfx = NULL;
  if (p->work[0] == 0) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->summonWait = 0;
  }
  Gallisni_Update(p);
}

// 子はキーナイト系のエルフか画面から離れると消える, そのあと倒されたか, 属性攻撃を受けたか, 凍っているかを見てから mode[1] の処理を呼ぶ
void Gallisni_Update(Gallisni* p) {
  if (p->work[0] == 1) {
    if (FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(128)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }
  if (Gallisni_TryKill(p)) return;
  Gallisni_ApplyElementHit(p);
  if (Gallisni_UpdateFrozen(p)) return;
  (sGallisniUpdates1[p->mode[1]])(p);
  (sGallisniUpdates2[p->mode[1]])(p);
}

// 倒れ方ごとの処理を呼ぶ
void Gallisni_Die(Gallisni* p) { (sGallisniDeads[p->mode[1]])(p); }

void nop_0808737c(Gallisni* p) {}

// リコイルロッドで突かれたら吹き飛ぶ (mode 7)
void Gallisni_CheckRecoil(Gallisni* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 属性エフェクトが消えたら攻撃判定を戻し, 凍っていなければ動き出す (mode 3)
void Gallisni_WaitElement(Gallisni* p) {
  Entity* elfx = p->elfx;
  if (elfx == NULL || Element_IsEffectDone(elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[2]);
    if (!IsFrozen(p)) p->mode[1] = 3, p->mode[2] = 0;
  }

  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 属性エフェクトが付いている間, 止まった姿にして攻撃判定を外す
void Gallisni_Mode0(Gallisni* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(103, 3));
    UpdateSpriteAnimation(p);
    Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[3]);
    p->mode[2]++;
  }
}

// 親が 128 フレーム待つ, 途中のコマで攻撃判定を付ける
void Gallisni_Mode1(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[0]);
      p->work[2] = 128;
      p->renderPrio = 15;
      SetSpriteAnimation(p, MOTION(103, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 8) Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[1]);
      break;
    }
  }
}

// 親が 24 フレーム, 子を呼んだあとは呼べるようになるまで待ってから mode 1 に戻る
void Gallisni_Mode2(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 24;
      Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(103, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->summonWait != 0) p->summonWait--;
      if (p->work[2] != 0) p->work[2]--;
      if (p->work[2] == 0 && p->summonWait == 0) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 子が呼ばれた隅から画面の内側へ 10 フレーム横に進んで mode 4 に移る
void Gallisni_Mode3(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 14;
      Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[2]);
      SET_FACING(p, p->work[2] & 1);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = (p->work[2] & 1) * PIXEL(8) - PIXEL(4);
      p->work[3] = 10;
      SetSpriteAnimation(p, MOTION(103, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[3] == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 子が今の位置の上か下 12px を中心に半径 12px の半円を描いて回り, 回り終えたら mode 5 に移る
void Gallisni_Mode4(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      UNK_COORD(p)->x = p->pos.x;
      y = p->pos.y + PIXEL(12);
      UNK_COORD(p)->y = y - ((p->work[2] >> 1) & 1) * PIXEL(24);
      VELOCITY(p)->x = 0;
      p->work[3] = !(p->flags & X_FLIP);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = UNK_COORD(p)->x;
      if (!(p->work[2] & 1)) {
        p->pos.x -= SIN(VELOCITY(p)->x >> 8) * 12;
      } else {
        p->pos.x += SIN(VELOCITY(p)->x >> 8) * 12;
      }
      p->pos.y = UNK_COORD(p)->y;
      if (!((p->work[2] >> 1) & 1)) {
        p->pos.y -= COS(VELOCITY(p)->x >> 8) * 12;
      } else {
        p->pos.y += COS(VELOCITY(p)->x >> 8) * 12;
      }
      VELOCITY(p)->x += PIXEL(12);
      if (VELOCITY(p)->x >= PIXEL(128)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      if (VELOCITY(p)->x < PIXEL(42)) {
        SetSpriteAnimation(p, MOTION(103, 4));
      } else if (VELOCITY(p)->x < PIXEL(84)) {
        SetSpriteAnimation(p, MOTION(103, 5));
      } else {
        SET_FACING(p, p->work[3]);
        SetSpriteAnimation(p, MOTION(103, 4));
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 子が呼ばれた隅の側へ 4 フレーム戻って mode 6 に移る
void Gallisni_Mode5(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(4);
      VELOCITY(p)->x -= (p->work[2] & 1) * PIXEL(8);
      p->work[3] = 4;
      SetSpriteAnimation(p, MOTION(103, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[3] == 0) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      break;
    }
  }
}

// Mode4 の左右逆の半円を描いて元の側へ回り, 回り終えたら mode 3 からくり返す
void Gallisni_Mode6(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      UNK_COORD(p)->x = p->pos.x;
      y = p->pos.y + PIXEL(12);
      UNK_COORD(p)->y = y - ((p->work[2] >> 1) & 1) * PIXEL(24);
      VELOCITY(p)->x = 0;
      p->work[3] = !(p->flags & X_FLIP);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = UNK_COORD(p)->x;
      if (!(p->work[2] & 1)) {
        p->pos.x += SIN(VELOCITY(p)->x >> 8) * 12;
      } else {
        p->pos.x -= SIN(VELOCITY(p)->x >> 8) * 12;
      }
      p->pos.y = UNK_COORD(p)->y;
      if (!((p->work[2] >> 1) & 1)) {
        p->pos.y -= COS(VELOCITY(p)->x >> 8) * 12;
      } else {
        p->pos.y += COS(VELOCITY(p)->x >> 8) * 12;
      }
      VELOCITY(p)->x += PIXEL(12);
      if (VELOCITY(p)->x >= PIXEL(128)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      if (VELOCITY(p)->x < PIXEL(42)) {
        SetSpriteAnimation(p, MOTION(103, 4));
      } else if (VELOCITY(p)->x < PIXEL(84)) {
        SetSpriteAnimation(p, MOTION(103, 5));
      } else {
        SET_FACING(p, p->work[3]);
        SetSpriteAnimation(p, MOTION(103, 4));
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 倒されたとき, 煙と破片を出してアイテム, スコア, ディスクの判定をして消える
void Gallisni_Death0(Gallisni* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7ffc((Entity*)p, &c, (MotionID*)sGallisniMotions, 3);
  TryDropItem(4, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたとき, ゼロと反対へ斬られた姿で破片を飛ばしながら落ち, 地形に当たるか 24 フレームたつと爆発する (Gallisni_Death0)
void Gallisni_Death1(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      SET_FACING(p, isRight);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(103, 7));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = PIXEL(0.375);
      FUN_080b857c((Entity*)p, &p->pos, &c, 64, (MotionID*)&sGallisniMotions[3], 24);
      VELOCITY(p)->x = c.x / 2;
      VELOCITY(p)->y = 0;
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) Gallisni_Death0(p);
      break;
    }
  }
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 地形か何かに当たったら倒れる
void Gallisni_Mode7(Gallisni* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, y, dy, len;
      Hitbox_SetDefs(&p->body, &sGallisniHitboxDefs[4]);
      SetSpriteAnimation(p, MOTION(103, 3));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y - PIXEL(24);
      VELOCITY(p)->y = dy = y - pZero2->pos.y;
      len = (dx >> 8) * (dx >> 8);
      len += (dy >> 8) * (dy >> 8);
      len = Sqrt(len) << 8;
      if (len != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
        VELOCITY(p)->x *= 6;
        VELOCITY(p)->y *= 6;
      } else {
        VELOCITY(p)->x = PIXEL(6);
        VELOCITY(p)->y = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) Gallisni_Death0(p);
      break;
    }
  }
}
