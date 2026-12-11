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
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/broken_part.h"
#include "world.h"

typedef struct PantheonHunter {
  HITBOX_ENTITY_HDR;
  Coords32 home;    // 0xB4, 置かれた位置, ここから PIXEL(40) までを歩く, Mode12 で着いた床の y に変わる
  bool8 isRight;    // 0xBC
  bool8 walkRight;  // 0xBD, 右へ歩くか (Walk, Mode12)
  bool8 recoiled;   // 0xBE, リコイルロッドで飛ばされた
  u8 unk_bf;        // 0xBF
  Entity* elfx;     // 0xC0, Element FX
} PantheonHunter;
static_assert(sizeof(PantheonHunter) == sizeof(Enemy));

typedef void (*PantheonHunterFunc)(PantheonHunter*);

void CreatePHunterDebris(Coords32* c, u8 kind, bool8 xflip, bool8 isRight);

static const PantheonHunterFunc sPantheonHunterUpdates[13];
static const PantheonHunterFunc sPantheonHunterDeads[3];
static const HitboxDef sPantheonHunterHitboxDefs[];
static const BrokenPartDef sPantheonHunterBrokenParts[4];
static const s32 sPantheonHunterFrontXs[2];
static const Coords32 sPantheonHunterElfxOffset;

static void PantheonHunter_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void PantheonHunter_Init(PantheonHunter* p);
static void PantheonHunter_Update(PantheonHunter* p);
static void PantheonHunter_Die(PantheonHunter* p);

const EnemyRoutine gPantheonHunterRoutine = {
    [ENTITY_INIT] = (void*)PantheonHunter_Init,
    [ENTITY_UPDATE] = (void*)PantheonHunter_Update,
    [ENTITY_DIE] = (void*)PantheonHunter_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

PantheonHunter* CreatePantheonHunter(Coords32* c, u8 r1, u8 r2) {
  PantheonHunter* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_HUNTER);
    p->pos = *c;
    p->work[0] = r1;
    p->work[1] = r2;
  }
  return p;
}

// 改造カードで HP を決めて当たり判定を付け, 種類 2 は Mode12 で跳ね, ほかは床に置いてゼロの方へ歩き出す
static void PantheonHunter_Init(PantheonHunter* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
  UpdateSpriteAnimation(p);
  if (FLAG(gSystemSaveData.flags, MOD_P_HUNTER) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sPantheonHunterHitboxDefs, 10, NULL);
  } else {
    INIT_BODY(p, sPantheonHunterHitboxDefs, 6, NULL);
  }
  HitboxBody_SetOnHit(PantheonHunter_OnHit, &p->body);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  if (p->work[0] == 2) {
    p->mode[1] = 12;
    p->walkRight = p->work[1];
  } else {
    if (p->work[0] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 6;
    if (p->pos.x < pZero2->pos.x) {
      p->walkRight = TRUE;
    } else {
      p->walkRight = FALSE;
    }
  }
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->elfx = NULL;
  p->recoiled = FALSE;
  SET_FACING(p, p->walkRight);
  PantheonHunter_Update(p);
}

static void PantheonHunter_Mode0(PantheonHunter* p);
static void PantheonHunter_Mode1(PantheonHunter* p);
static void PantheonHunter_Mode2(PantheonHunter* p);
static void PantheonHunter_Mode3(PantheonHunter* p);
static void PantheonHunter_Mode4(PantheonHunter* p);
static void PantheonHunter_Mode5(PantheonHunter* p);
static void PantheonHunter_Walk(PantheonHunter* p);
static void PantheonHunter_RaiseArm(PantheonHunter* p);
static void PantheonHunter_ShotBuster(PantheonHunter* p);
static void PantheonHunter_Mode9(PantheonHunter* p);
static void PantheonHunter_Mode10(PantheonHunter* p);
static void PantheonHunter_Mode11(PantheonHunter* p);
static void PantheonHunter_Mode12(PantheonHunter* p);

static void PantheonHunter_StickToFloor(PantheonHunter* p);
static void PantheonHunter_CheckRecoil(PantheonHunter* p);

static const PantheonHunterFunc sPantheonHunterUpdates[13] = {
    PantheonHunter_Mode0,
    PantheonHunter_Mode1,
    PantheonHunter_Mode2,
    PantheonHunter_Mode3,
    PantheonHunter_Mode4,
    PantheonHunter_Mode5,
    PantheonHunter_Walk,
    PantheonHunter_RaiseArm,
    PantheonHunter_ShotBuster,
    PantheonHunter_Mode9,
    PantheonHunter_Mode10,
    PantheonHunter_Mode11,
    PantheonHunter_Mode12,
};

// メットール化かキャリービーから落ちた個体が画面から離れたら消え, 倒されるかトゲで倒れ, 属性エフェクト中は落ちるだけ, 凍ったら歩きに戻し, そうでなければ mode[1] の処理を呼ぶ
static void PantheonHunter_Update(PantheonHunter* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == 2 && (Camera_GetDistance(CAM, &p->pos) > PIXEL(64) || (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE) && IS_MMBN4_DATA_SAVED()))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  PantheonHunter_CheckRecoil(p);
  if (p->mode[1] == 2) {
    PantheonHunter_Mode2(p);
    return;
  }
  if (((p->body).status & BODY_STATUS_DEAD) || (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8)) & TATTR_SPIKE)) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PantheonHunter_Die(p);
    return;
  }
  if (Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(8)) != 0) {
    p->pos.x += Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(8));
    p->mode[1] = 0, p->mode[2] = 0;
  }
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &sPantheonHunterElfxOffset);
    if (p->elfx != NULL) VELOCITY(p)->x = VELOCITY(p)->y = 0;
  }
  if (p->elfx != NULL) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
    UpdateSpriteAnimation(p);
    Hitbox_SetDefs(&p->body, &sPantheonHunterHitboxDefs[1]);
    if (!Collision_GetAttrAt(p->pos.x, p->pos.y + 1)) {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    } else {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    }
    if (Element_IsEffectDone(p->elfx)) {
      p->elfx = NULL;
      Hitbox_SetDefs(&p->body, &sPantheonHunterHitboxDefs[0]);
      p->mode[1] = 0, p->mode[2] = 1;
    }
    return;
  }
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
    UpdateSpriteAnimation(p);
    Hitbox_SetDefs(&p->body, &sPantheonHunterHitboxDefs[0]);
    p->elfx = NULL;
    if (Collision_GetAttrAt(p->pos.x, p->pos.y) || p->work[0] == 1) {
      if (Collision_FindFloorY(p->pos.x, p->pos.y) != Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y)) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      }
    }
    p->mode[1] = 6, p->mode[2] = 0;
    return;
  }
  PantheonHunter_StickToFloor(p);
  (sPantheonHunterUpdates[p->mode[1]])(p);
}

static void PantheonHunter_Death0(PantheonHunter* p);
static void PantheonHunter_Death1(PantheonHunter* p);
static void PantheonHunter_Death2(PantheonHunter* p);

static const PantheonHunterFunc sPantheonHunterDeads[3] = {
    PantheonHunter_Death0,
    PantheonHunter_Death1,
    PantheonHunter_Death2,
};

// 倒され方を決めてから (斬られたら破片を出す), メットール化なら消え, そうでなければモードに応じた倒れ方を呼ぶ
static void PantheonHunter_Die(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8));
    if ((attr & TATTR_SPIKE) || p->recoiled) {
      p->mode[1] = 0;
    } else if ((p->body).status & BODY_STATUS_SLASHED) {
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(20);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), p->isRight);
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    EXIT_BODY(p);
    p->mode[2]++;
  }
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  } else {
    (sPantheonHunterDeads[p->mode[1]])(p);
  }
}

// 床の上を歩くモードの間, 足もとに地形があれば床に合わせ, なければ Mode0 で落ちる
static void PantheonHunter_StickToFloor(PantheonHunter* p) {
  if (p->mode[1] > 1 && p->mode[1] != 12) {
    if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8))) {
      p->pos.y -= PIXEL(16);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    } else {
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// リコイルロッドで突かれたら Mode2 に移る
static void PantheonHunter_CheckRecoil(PantheonHunter* p) {
  if (p->mode[1] != 2 && ((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 落ちていき, はしご以外の地形に着いたら Mode5 で止まってから Mode6 に移る
static void PantheonHunter_Mode0(PantheonHunter* p) {
  TileAttr attr;
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
    VELOCITY(p)->x = VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.y += VELOCITY(p)->y;
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != TILE_LADDER && attr != 0) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 5, p->mode[2] = 0;
    p->mode[3] = 6;
  }
}

static void PantheonHunter_Mode1(PantheonHunter* _) {}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 地形に当たったら倒れる
static void PantheonHunter_Mode2(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    s32 dx, dy, len;
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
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
    p->recoiled = TRUE;
    Hitbox_SetDefs(&p->body, &sPantheonHunterHitboxDefs[2]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y) || Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y - PIXEL(24))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PantheonHunter_Die(p);
  }
}

static void PantheonHunter_Mode3(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
}

static void PantheonHunter_Mode4(PantheonHunter* _) {}

// 止まって 31 フレーム待ち, mode[3] に覚えたモードへ戻る
static void PantheonHunter_Mode5(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
    p->work[2] = 30;
    VELOCITY(p)->x = VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->work[2]-- == 0) p->mode[1] = p->mode[3], p->mode[2] = 0;
}

// home から PIXEL(40) の範囲を歩き, 段差や壁や端で Mode9 に止まり, 前の近くにゼロがいれば腕を上げる
static void PantheonHunter_Walk(PantheonHunter* p) {
  s32 x, top, below;
  if (p->work[0] == 1) {
    p->mode[1] = 11;
    PantheonHunter_Mode11(p);
    return;
  }
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 9));
    if (p->walkRight) {
      VELOCITY(p)->x = PIXEL(0.5);
    } else {
      VELOCITY(p)->x = -PIXEL(0.5);
    }
    SET_FACING(p, p->walkRight);
    p->mode[2]++;
  } else {
    p->pos.x += VELOCITY(p)->x;
  }
  UpdateSpriteAnimation(p);
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8))) {
    p->mode[1] = 0, p->mode[2] = 0;
    return;
  }
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  x = p->pos.x + sPantheonHunterFrontXs[p->walkRight];
  top = p->pos.y - PIXEL(8);
  below = p->pos.y + PIXEL(10);
  if (Collision_GetAttrAt(x, top) || !Collision_GetAttrAt(x, below)) {
    p->mode[1] = 9, p->mode[2] = 0;
    return;
  }
  if (p->flags & X_FLIP) {
    if (p->pos.x > (p->home).x + PIXEL(40)) {
      p->mode[1] = 9, p->mode[2] = 0;
      return;
    }
  } else {
    if (p->pos.x < (p->home).x - PIXEL(40)) {
      p->mode[1] = 9, p->mode[2] = 0;
      return;
    }
  }
  if (gProjectileHeaderPtr->remaining > 6) {
    if ((pZero2->pos.x <= p->pos.x) != ((p->flags >> 4) & 1) && (pZero2->pos.x - p->pos.x >= -PIXEL(110) && pZero2->pos.x - p->pos.x <= PIXEL(110)) && (pZero2->pos.y - p->pos.y >= -PIXEL(80) && pZero2->pos.y - p->pos.y <= PIXEL(80))) {
      p->mode[3] = p->mode[1];
      p->mode[1] = 7, p->mode[2] = 0;
    }
  }
}

// 腕を上げて 31 フレーム構え, ShotBuster に移る
static void PantheonHunter_RaiseArm(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 1));
    p->work[2] = 30;
    VELOCITY(p)->x = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->work[2]-- == 0) p->mode[1] = 8, p->mode[2] = 0;
}

// 腕のバスターから 3 発撃ち, 48 フレームで Mode5 に移る
static void PantheonHunter_ShotBuster(PantheonHunter* p) {
  Coords32 c;
  Entity* lemon;
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 2));
    p->work[2] = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  switch (p->work[2]) {
    case 0:
    case 5:
    case 10: {
      c.y = p->pos.y - PIXEL(18);
      if (p->flags & X_FLIP) {
        c.x = p->pos.x + PIXEL(27);
        lemon = CreateLemon(&c, PIXEL(2.25), 0x80);
      } else {
        c.x = p->pos.x - PIXEL(27);
        lemon = CreateLemon(&c, PIXEL(2.25), 0);
      }
      if (lemon != NULL) PlaySound(SE_ENEMY_SHOT);
      break;
    }
    case 48: {
      p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
  p->work[2]++;
}

// 立ち止まって 31 フレーム待ち, 前の近くにゼロがいれば腕を上げて撃ち (RaiseArm), いなければ向きを変えて Mode6 で歩く
static void PantheonHunter_Mode9(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
    p->work[2] = 30;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (gProjectileHeaderPtr->remaining > 6) {
    if ((pZero2->pos.x <= p->pos.x) != ((p->flags >> 4) & 1) && (pZero2->pos.x - p->pos.x >= -PIXEL(110) && pZero2->pos.x - p->pos.x <= PIXEL(110)) && (pZero2->pos.y - p->pos.y >= -PIXEL(80) && pZero2->pos.y - p->pos.y <= PIXEL(80))) {
      p->mode[3] = p->mode[1];
      p->mode[1] = 7, p->mode[2] = 0;
      return;
    }
  }
  if (p->work[2]-- == 0) {
    p->mode[1] = 6, p->mode[2] = 0;
    p->walkRight = !p->walkRight;
    PantheonHunter_Walk(p);
  }
}

// 減速しながら滑り, 32 フレームで Mode0 に戻る
static void PantheonHunter_Mode10(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
    UNK_COORD(p)->x = VELOCITY(p)->x / 32;
    p->work[2] = 31;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  VELOCITY(p)->x -= UNK_COORD(p)->x;
  if (p->work[2]-- == 0) p->mode[1] = 0, p->mode[2] = 0;
}

// 立ち止まってゼロの方を向き, 前の近くにゼロがいれば腕を上げて撃つ (RaiseArm)
static void PantheonHunter_Mode11(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 0));
    VELOCITY(p)->x = VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  SET_FACING(p, p->pos.x < pZero2->pos.x);
  if (gProjectileHeaderPtr->remaining > 6) {
    if ((pZero2->pos.x <= p->pos.x) != ((p->flags & X_FLIP) != 0) && (pZero2->pos.x - p->pos.x >= -PIXEL(110) && pZero2->pos.x - p->pos.x <= PIXEL(110)) && (pZero2->pos.y - p->pos.y >= -PIXEL(80) && pZero2->pos.y - p->pos.y <= PIXEL(80))) {
      p->mode[3] = p->mode[1];
      p->mode[1] = 7, p->mode[2] = 0;
    }
  }
}

// walkRight の向きへ跳ね上がって落ち, 床に着いたらその高さを覚えて Mode5 に移る
static void PantheonHunter_Mode12(PantheonHunter* p) {
  if (p->mode[2] == 0) {
    if (p->walkRight) {
      VELOCITY(p)->x = 128;
    } else {
      VELOCITY(p)->x = -128;
    }
    VELOCITY(p)->y = -PIXEL(3);
    p->mode[2]++;
  }
  SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 9));
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->home.y = p->pos.y;
    p->mode[1] = 5, p->mode[2] = 0;
  }
}

// 倒されたら崩れたあと 3 つの破片と煙を散らし, アイテム, スコア, ディスクの判定をして消える
static void PantheonHunter_Death0(PantheonHunter* p) {
  Coords32 c;
  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(24);
    CreateBrokenPart(&c, &sPantheonHunterBrokenParts[0], 0, p->isRight | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&c, &sPantheonHunterBrokenParts[1], 0, p->isRight | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&c, &sPantheonHunterBrokenParts[2], 0, p->isRight | ((p->flags & X_FLIP) ? X_FLIP : 0));
    c.y = p->pos.y - PIXEL(16);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
    c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x1F);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
    c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x1F);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    PlaySound(SE_ENEMY_EXPLODE);
    TryDropItem(4, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

// リコイルロッドで倒されたら, 跳ね上がって落ち, 床に着いたら 3 つの破片と煙を散らしてアイテム, スコア, ディスクの判定をして消える
static void PantheonHunter_Death1(PantheonHunter* p) {
  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 4));
    if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8))) {
      CreatePHunterDebris(&p->pos, 0, (p->flags >> 4) & 1, p->isRight);
    } else {
      CreateBrokenPart(&p->pos, &sPantheonHunterBrokenParts[3], 0, p->flags & X_FLIP);
    }
    p->pos.y -= PIXEL(32);
    if (p->isRight) {
      VELOCITY(p)->x = -128;
    } else {
      VELOCITY(p)->x = 128;
    }
    VELOCITY(p)->y = -PIXEL(1);
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8))) {
    CreateBrokenPart(&p->pos, &sPantheonHunterBrokenParts[0], 0, p->isRight | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&p->pos, &sPantheonHunterBrokenParts[1], 0, p->isRight | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBrokenPart(&p->pos, &sPantheonHunterBrokenParts[2], 0, p->isRight | ((p->flags & X_FLIP) ? X_FLIP : 0));
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    TryDropItem(4, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

// 0x080656CC
static void PantheonHunter_Death2(PantheonHunter* p) {
  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
}

// 0x080656F4
static void PantheonHunter_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_WHITE) {
    Entity* q = (Entity*)body->opponent->owner;
    PantheonHunter* p = (PantheonHunter*)body->owner;
    p->isRight = q->pos.x > p->pos.x;
  }
}

static const HitboxDef sPantheonHunterHitboxDefs[3] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-16), PIXEL(18), PIXEL(16)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-2), PIXEL(-18), PIXEL(20), PIXEL(34)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_NEUTRAL,
           damage : 2,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-16), PIXEL(16), PIXEL(16)},
           },
};

static const BrokenPartDef sPantheonHunterBrokenParts[4] = {
    [0] = {
           m : MOTION(OM019_PANTHEON_HUNTER, 6),
           lifetime : 0xFF,
           flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
           offset : {PIXEL(0), PIXEL(0)},
           velocity : {PIXEL(0.5), PIXEL(-5)},
           velocityRandMask : {0xFF, 0x1FF},
           accel : {PIXEL(0), PIXEL(0.25)},
           wallCheckDist : {PIXEL(2), PIXEL(2)},
           },
    [1] = {
           m : MOTION(OM019_PANTHEON_HUNTER,                                7),
           lifetime : 0xFE,
           flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
           offset : {PIXEL(0), PIXEL(0)},
           velocity : {PIXEL(0.5), PIXEL(-2)},
           velocityRandMask : {0x7F, 0x7F},
           accel : {PIXEL(0), PIXEL(0.25)},
           wallCheckDist : {PIXEL(2), PIXEL(2)},
           },
    [2] = {
           m : MOTION(OM019_PANTHEON_HUNTER,  8),
           lifetime : 0xFE,
           flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
           offset : {PIXEL(0), PIXEL(0)},
           velocity : {PIXEL(1), PIXEL(-3)},
           velocityRandMask : {0x1FF, 0x1FF},
           accel : {PIXEL(0), PIXEL(0.25)},
           wallCheckDist : {PIXEL(2), PIXEL(2)},
           },
    [3] = {
           m : MOTION(OM019_PANTHEON_HUNTER, 5),
           lifetime : 0xFF,
           flags : BROKEN_PART_DIE_EXPLOSION,
           offset : {PIXEL(0), PIXEL(0)},
           velocity : {PIXEL(0), PIXEL(0)},
           velocityRandMask : {0, 0},
           accel : {PIXEL(0), PIXEL(0.25)},
           wallCheckDist : {PIXEL(8), PIXEL(2)},
           },
};

static const Coords32 sPantheonHunterElfxOffset = {0, PIXEL(-16)};

static const s32 sPantheonHunterFrontXs[2] = {PIXEL(-8.5), PIXEL(8.5)};  // Mode6 で前の足もとを見る x のずれ, walkRight (右向きか) で引く
