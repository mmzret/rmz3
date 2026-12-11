#include "enemy/omega_zx_x.h"

#include "bg.h"
#include "enemy.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "palette.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/exceed_buster_neo_window.h"
#include "vm.h"
#include "window.h"

// OmegaZX のスプライト部分 (というか手前の X っぽい部分)

u32 u32_020302ac = 0;  // 0x020302AC
u32 u32_020302b0 = 0;  // 0x020302B0
u32 u32_020302b4 = 0;  // 0x020302B4

typedef void (*OmegaZX_XFunc)(OmegaZX_X*);

static const HitboxDef sOmegaZX_XHitboxDefs[];

static void OmegaZX_X_Init(OmegaZX_X*);
static void OmegaZX_X_Update(OmegaZX_X*);
static void OmegaZX_X_Die(OmegaZX_X*);

const EnemyRoutine gOmegaZX_XRoutine = {
    [ENTITY_INIT] = (void*)OmegaZX_X_Init,
    [ENTITY_UPDATE] = (void*)OmegaZX_X_Update,
    [ENTITY_DIE] = (void*)OmegaZX_X_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmegaZX_X(Coords32* c, u8 kind, Entity* boss) {
  OmegaZX_X* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_OMEGA_ZX_X);
    p->pos = *c;
    p->work[0] = kind, p->work[1] = 0;
    p->owner = (void*)boss;
  }
  return (Entity*)p;
}

static OmegaZX_X* unused_FUN_080924a8(Entity* e, u8 kind) {
  OmegaZX_X* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_OMEGA_ZX_X);
    p->work[0] = kind, p->work[1] = 1;
    p->owner = (void*)e;
  }
  return p;
}

static void OmegaZX_X_OnHit(HitboxBody*, Coords32*, Coords32*);

static void OmegaZX_X_Init(OmegaZX_X* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  SET_FACING(p, FALSE);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sOmegaZX_XHitboxDefs, 1, OmegaZX_X_OnHit);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  (p->c).x = 0, (p->c).y = 0;
  {
    p->pos.y = ((p->owner)->pos).y;
    p->pos.x = (p->c).x + ((p->owner)->pos).x;
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = (p->owner)->uniqueID;
  }
  OmegaZX_X_Update(p);
}

void OmegaZX_X_Kind0Mode0(OmegaZX_X*);
void OmegaZX_X_Kind0Mode1(OmegaZX_X*);
void OmegaZX_X_Kind0Mode2(OmegaZX_X*);
static void OmegaZX_X_FollowParent(OmegaZX_X*);
void OmegaZX_X_Kind1Mode0(OmegaZX_X*);
void OmegaZX_X_Kind1Mode1(OmegaZX_X*);
void OmegaZX_X_Kind1Mode2(OmegaZX_X*);
void OmegaZX_X_Kind2Mode0(OmegaZX_X*);
void OmegaZX_X_Kind2Mode1(OmegaZX_X*);
void OmegaZX_X_Kind2Mode2(OmegaZX_X*);
void OmegaZX_X_Kind2Mode3(OmegaZX_X*);
void OmegaZX_X_Kind2Mode7(OmegaZX_X*);

// 本体が消えたら一緒に消え, そうでなければ部位 (work[0]) とモードに応じた処理を呼ぶ
static void OmegaZX_X_Update(OmegaZX_X* p) {
  static const OmegaZX_XFunc sOmegaZX_XKind0Updates[4] = {
      OmegaZX_X_Kind0Mode0,
      OmegaZX_X_Kind0Mode1,
      OmegaZX_X_Kind0Mode2,
      OmegaZX_X_FollowParent,
  };
  static const OmegaZX_XFunc sOmegaZX_XKind1Updates[4] = {
      OmegaZX_X_Kind1Mode0,
      OmegaZX_X_Kind1Mode1,
      OmegaZX_X_Kind1Mode2,
      OmegaZX_X_FollowParent,
  };
  static const OmegaZX_XFunc sOmegaZX_XKind2Updates[8] = {
      OmegaZX_X_Kind2Mode0,
      OmegaZX_X_Kind2Mode1,
      OmegaZX_X_Kind2Mode2,
      OmegaZX_X_Kind2Mode3,
      OmegaZX_X_FollowParent,
      OmegaZX_X_FollowParent,
      OmegaZX_X_FollowParent,
      OmegaZX_X_Kind2Mode7,
  };

  static const OmegaZX_XFunc* const sOmegaZX_XUpdates[3] = {
      sOmegaZX_XKind0Updates,
      sOmegaZX_XKind1Updates,
      sOmegaZX_XKind2Updates,
  };  // 0x08369A78

  if ((p->owner)->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  } else {
    (sOmegaZX_XUpdates[p->work[0]][p->mode[1]])(p);
  }
}

void OmegaZX_X_Death0(OmegaZX_X*);
void OmegaZX_X_Death1(OmegaZX_X*);

static void OmegaZX_X_Die(OmegaZX_X* p) {
  static const OmegaZX_XFunc sOmegaZX_XDeads[2] = {
      OmegaZX_X_Death0,
      OmegaZX_X_Death1,
  };  // 0x08369A84
  (sOmegaZX_XDeads[p->mode[1]])(p);
}

// 本体が倒れたときの動き, 部位ごとに本体の決まった位置へ寄せたり回したりする
void OmegaZX_X_Death0(OmegaZX_X* p) {
  Entity* parent;
  s32 v;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        p->flags |= DISPLAY;
        SET_FACING(p, FALSE);
        SET_YFLIP(p, FALSE);
        p->angle = 0;
        SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 1));
        p->mode[2] = 1;
      } else {
        p->flags |= DISPLAY;
        SET_FACING(p, FALSE);
        SET_YFLIP(p, FALSE);
        p->angle = 0;
      }
      UpdateSpriteAnimation(p);
      EXIT_BODY(p);
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->work[2] = 20;
      break;
    }
    case 1: {
      if (p->work[0] == 0) {
        Entity* q = p->owner;
        s32 y = p->pos.y + PIXEL(56);
        p->pos.y += Q8_MUL_FLOOR(q->pos.y - y, Q8(0.094));
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 11: {
      p->pos.x -= PIXEL(46);
      p->pos.y -= PIXEL(80);
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 1));
      UpdateSpriteAnimation(p);
      p->mode[2] = 20;
      break;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && (p->work[2] == 0 || --p->work[2] == 0)) {
        if (p->work[3] < 252) {
          p->work[3] += 3;
        } else {
          p->work[3] = 255;
          p->mode[2]++;
        }
        p->angle = p->work[3];
      }
      break;
    }
    case 16: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 0));
      SET_FACING(p, FALSE);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 17: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2] = 20;
      break;
    }
    case 20: {
      UpdateSpriteAnimation(p);
      if (p->work[0] == 1) {
        parent = p->owner;
        v = p->pos.x + PIXEL(19);
        p->pos.x += Q8_MUL_FLOOR(parent->pos.x - v, Q8(0.094));
        v = p->pos.y + PIXEL(58);
        p->pos.y += Q8_MUL_FLOOR(parent->pos.y - v, Q8(0.094));
      }
      break;
    }
    case 30: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 煙を出して消える
void OmegaZX_X_Death1(OmegaZX_X* p) {
  if (p->mode[2] == 0) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    PlaySound(SE_ENEMY_EXPLODE);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

// スクリプトの合図 (flags の bit0) を待って姿を見せ, Mode1 に移る
void OmegaZX_X_Kind0Mode0(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->owner)->actor)->signals & (1 << 0)) {
        p->flags |= DISPLAY;
        SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 0));
        UpdateSpriteAnimation(p);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// すぐに Mode2 に移る
void OmegaZX_X_Kind0Mode1(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 本体の位置から c だけずらした所について行く
void OmegaZX_X_Kind0Mode2(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 0));
      SET_FACING(p, FALSE);
      Hitbox_SetDefs(&p->body, &sOmegaZX_XHitboxDefs[3]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = (p->c).y + ((p->owner)->pos).y;
      p->pos.x = (p->c).x + ((p->owner)->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スクリプトの合図 (flags の bit0) を待って姿を見せ, Mode1 に移る
void OmegaZX_X_Kind1Mode0(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->owner)->actor)->signals & (1 << 0)) {
        p->flags |= DISPLAY;
        SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 1));
        UpdateSpriteAnimation(p);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// すぐに Mode2 に移る
void OmegaZX_X_Kind1Mode1(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 本体について行き, 縦は少し遅れて追う
void OmegaZX_X_Kind1Mode2(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 1));
      SET_FACING(p, FALSE);
      Hitbox_SetDefs(&p->body, &sOmegaZX_XHitboxDefs[5]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2] += 2;
      p->pos.y += Q8_MUL_FLOOR(((p->c).y + ((p->owner)->pos).y) - p->pos.y, Q8(0.063));
      p->pos.x = (p->c).x + ((p->owner)->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スクリプトの合図 (flags の bit0) を待って姿を見せ, Mode1 に移る
void OmegaZX_X_Kind2Mode0(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->owner)->actor)->signals & (1 << 0)) {
        p->flags |= DISPLAY;
        SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 2));
        UpdateSpriteAnimation(p);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// すぐに Mode2 に移る
void OmegaZX_X_Kind2Mode1(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 本体について行き, 本体が Mode4 になったら Mode3, Mode8 になったら Mode7 に移る
void OmegaZX_X_Kind2Mode2(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 2));
      SET_FACING(p, FALSE);
      Hitbox_SetDefs(&p->body, &sOmegaZX_XHitboxDefs[1]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->link = NULL;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = (p->c).y + ((p->owner)->pos).y;
      p->pos.x = (p->c).x + ((p->owner)->pos).x;
      UpdateSpriteAnimation(p);
      switch ((p->owner)->mode[1]) {
        case 4: {
          p->link = NULL;
          p->mode[1] = 3, p->mode[2] = 0;
          break;
        }
        case 8: {
          p->link = NULL;
          p->mode[1] = 7, p->mode[2] = 0;
          break;
        }
      }
      break;
    }
  }
}

static const PixelCoords sOmegaZX_XChargeOffsets[5];
Entity* CreateOmegaZXProjKind0(Entity*, Coords32*, u8);
Entity* CreateOmegaZXBusterCharge(Entity*, Coords32*, u8);

// 画面の上の方へ出てバスターを溜め, 本体の合図で 3 発撃って戻る, 本体が倒れたら本体の所へ戻る
void OmegaZX_X_Kind2Mode3(OmegaZX_X* p) {
  if ((p->owner)->mode[0] > ENTITY_UPDATE && p->mode[2] < 10) p->mode[2] = 10;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 3));
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      p->pos.y = (p->c).y + ((p->owner)->pos).y;
      p->pos.x = (p->c).x + ((p->owner)->pos).x;
      UNK_COORD(p)->y = CAM->pos.y + PIXEL(30) - 1;
      UNK_COORD(p)->x = ((p->owner)->pos).x;
      PlaySound(SE_OMEGA_ZX_BUSTER_1);
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.125));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (p->work[2]++ % 10 == 0) {
        s32 i;
        for (i = 0; i < 5; i++) {
          Coords32 c;
          s32 x, y, dx, dy;
          // 表の位置から -3..4 ピクセルずらす
          x = sOmegaZX_XChargeOffsets[i % 5].x;
          dx = (RANDOM(gRng) & 7) - 3;
          c.x = PIXEL(dx + x);
          y = sOmegaZX_XChargeOffsets[i % 5].y;
          dy = (RANDOM(gRng) & 7) - 3;
          c.y = PIXEL(dy + y);
          CreateOmegaZXBusterCharge((Entity*)p, &c, 0);
        }
        p->work[3]++;
      }
      if ((p->owner)->mode[2] > 1) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 2));
      p->work[2] = 3;
      p->work[3] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.125));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0 && --p->work[3] == 0) {
        Coords32 c;
        c.x = p->pos.x + PIXEL(18);
        c.y = p->pos.y + PIXEL(7);
        CreateOmegaZXProjKind0((Entity*)p, &c, 0);
        PlaySound(SE_OMEGA_ZX_131);
        p->work[3] = 8;
        if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->pos.x += Q8_MUL_FLOOR(((p->c).x + ((p->owner)->pos).x) - p->pos.x, Q8(0.19));
      p->pos.y += Q8_MUL_FLOOR(((p->c).y + ((p->owner)->pos).y) - p->pos.y, Q8(0.19));
      UpdateSpriteAnimation(p);
      if ((p->owner)->mode[1] != 4) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      p->pos.x += Q8_MUL_FLOOR(((p->c).x + ((p->owner)->pos).x) - p->pos.x, Q8(0.063));
      p->pos.y += Q8_MUL_FLOOR(((p->c).y + ((p->owner)->pos).y) - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const PixelCoords sPixelCoords[6];
Entity* CreateOmegaZXProjKind8(Entity*);
Entity* CreateOmegaZXBusterCharge2(Entity*, Coords32*, Coords32*, u8);

// 画面の上の方からレーザーを溜めて撃ち, 窓 (ExceedBusterNeoWindow) で光の帯を描き, 撃ち終わったら本体の所へ戻る
// 643 対 663 命令, case 2 の粒の表は ((Coords32*)sPixelCoords)[0] で読むと毎回読み直す形が一致, 残りは窓の位置と case 6
// 窓の位置: 原典は gWindowRegBuffer の番地を先に作る 1 文で (d.x + x + PIXEL(120)) - pos.x を並べ替えずに計算する, 1 文だと x - (pos.x - PIXEL(120)) に畳まれ, x を変数に受けると式は合うが番地の位置がずれる
// case 6 は target が座標と速度を if の前で読んでいて &body を sp に退避する
NON_MATCH void OmegaZX_X_Kind2Mode7(OmegaZX_X* p) {
#ifdef NONMATCHING_C
  if ((p->owner)->mode[0] > ENTITY_UPDATE && p->mode[2] < 20) p->mode[2] = 20;
  if (!(gGameState.z2->flags & DISPLAY)) {
    if (p->mode[3] == 0) p->mode[3] = 1;
    if (p->mode[2] < 20) p->mode[2] = 20;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 3));
      p->work[2] = 40;
      VELOCITY(p)->x = PIXEL(18);
      VELOCITY(p)->y = -PIXEL(8);
      UNK_COORD(p)->y = CAM->pos.y - PIXEL(8) - 1;
      UNK_COORD(p)->x = ((p->owner)->pos).x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.125));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      if (p->work[2] != 0 && --p->work[2] == 0) {
        PlaySound(SE_OMEGA_ZX_BUSTER_1);
        p->work[2] = 40;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.125));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (p->work[2] % 10 == 0) {
        Coords32 c;
        s32 i;
        c = p->pos;
        c.x += PIXEL(14);
        c.y += PIXEL(7);
        for (i = 0; i < 6; i++) {
          Coords32 d;
          d.x = PIXEL(((Coords32*)sPixelCoords)[0].x);
          d.y = PIXEL(((Coords32*)sPixelCoords)[0].y);
          CreateOmegaZXBusterCharge2((Entity*)p, &c, &d, i);
        }
      }
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->work[2] = 14;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 2));
      p->work[2] = 60;
      if (gGameState.z2->flags & DISPLAY) {
        Entity* proj = CreateOmegaZXProjKind8(p->owner);
        if (proj != NULL) proj->link = (Entity*)p;
        p->link = (Entity*)CreateExceedBusterNeoWindow(p->owner);
        if (p->link != NULL) (p->link)->link = (Entity*)p;
        gPaletteManager.buf[0] = 0xFFFF;
      }
      p->beamWidth = 0;
      PlaySound(SE_OMEGA_ZX_BUSTER_2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.125));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      p->beamWidth += Q8_MUL_FLOOR(PIXEL(34) - p->beamWidth, Q8(0.063));
      Hitbox_SetDefs(&p->body, &sOmegaZX_XHitboxDefs[23 - (p->beamWidth >> 9)]);
      u32_020302b0 = (PIXEL(32) - p->beamWidth) >> 9;
      if (gGameState.z2->flags & DISPLAY) {
        s32 y;
        gWindowRegBuffer.winH.half[1] = ((VELOCITY(p)->x + p->pos.x + PIXEL(120) - CAM->pos.x) >> 8) & 0xFF;
        y = VELOCITY(p)->y + p->pos.y + PIXEL(80) - CAM->pos.y;
        gWindowRegBuffer.winV.half[1] = ((((y + PIXEL(32)) >> 8) - u32_020302b0) & 0xFF) | ((u32_020302b0 + (y >> 8)) << 8);
      }
      u32_020302b4 = (VELOCITY(p)->y + p->pos.y + PIXEL(80) - CAM->pos.y) >> 8;
      u32_020302ac = (VELOCITY(p)->x + p->pos.x + PIXEL(120) - CAM->pos.x) >> 8;
      UpdateSpriteAnimation(p);
      if (gGameState.z2->flags & DISPLAY) {
        gPaletteManager.buf[0] = 0xFFFF;
        if (p->work[2] & 1) {
          gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
          gWindowRegBuffer.winin[1] = 1;
        } else {
          gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        }
      }
      if (p->link != NULL) {
        ((ExceedBusterNeoWindow*)p->link)->u.window.x = u32_020302ac;
        ((ExceedBusterNeoWindow*)p->link)->u.window.top = u32_020302b4;
        ((ExceedBusterNeoWindow*)p->link)->u.window.inset = u32_020302b0;
      }
      p->work[2]++;
      if (p->beamWidth > PIXEL(32)) {
        p->beamWidth = PIXEL(32);
        p->work[2] = 60;
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      s32 x, y, dx, dy;
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.125));
      UNK_COORD(p)->y += 187;
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      p->beamWidth -= 102;
      Hitbox_SetDefs(&p->body, &sOmegaZX_XHitboxDefs[23 - (p->beamWidth >> 9)]);
      u32_020302b0 = (PIXEL(32) - p->beamWidth) >> 9;
      x = p->pos.x;
      y = p->pos.y;
      dx = VELOCITY(p)->x;
      dy = VELOCITY(p)->y;
      if (gGameState.z2->flags & DISPLAY) {
        s32 wy;
        gWindowRegBuffer.winH.half[1] = ((dx + x + PIXEL(120) - CAM->pos.x) >> 8) & 0xFF;
        wy = dy + y + PIXEL(80) - CAM->pos.y;
        gWindowRegBuffer.winV.half[1] = ((((wy + PIXEL(32)) >> 8) - u32_020302b0) & 0xFF) | ((u32_020302b0 + (wy >> 8)) << 8);
      }
      u32_020302b4 = (dy + y + PIXEL(80) - CAM->pos.y) >> 8;
      u32_020302ac = (dx + x + PIXEL(120) - CAM->pos.x) >> 8;
      UpdateSpriteAnimation(p);
      if (gGameState.z2->flags & DISPLAY) {
        gPaletteManager.buf[0] = 0xFFFF;
        if (p->work[2] & 1) {
          gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        } else {
          gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
          gWindowRegBuffer.winin[1] = 1;
        }
      }
      if (p->link != NULL) {
        ((ExceedBusterNeoWindow*)p->link)->u.window.x = u32_020302ac;
        ((ExceedBusterNeoWindow*)p->link)->u.window.top = u32_020302b4;
        ((ExceedBusterNeoWindow*)p->link)->u.window.inset = u32_020302b0;
      }
      if (p->work[2] != 0 && --p->work[2] == 0) {
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        Hitbox_SetDefs(&p->body, &sOmegaZX_XHitboxDefs[1]);
        p->work[2] = 30;
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->work[2] = 40;
        p->mode[2]++;
      }
      break;
    }
    case 11: {
      p->pos.x += Q8_MUL_FLOOR(((p->c).x + ((p->owner)->pos).x) - p->pos.x, Q8(0.19));
      p->pos.y += Q8_MUL_FLOOR(((p->c).y + ((p->owner)->pos).y) - p->pos.y, Q8(0.19));
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
    case 20: {
      gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
      SetSpriteAnimation(p, MOTION(CM182_OMEGA_ZX, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      p->pos.x += Q8_MUL_FLOOR(((p->c).x + ((p->owner)->pos).x) - p->pos.x, Q8(0.063));
      p->pos.y += Q8_MUL_FLOOR(((p->c).y + ((p->owner)->pos).y) - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/OmegaZX_X_Kind2Mode7.inc");
#endif
}

// 0x08093578
static void OmegaZX_X_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

// 本体の位置から c だけずらした所について行く
static void OmegaZX_X_FollowParent(OmegaZX_X* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = (p->c).y + ((p->owner)->pos).y;
      p->pos.x = (p->c).x + ((p->owner)->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sOmegaZX_XHitboxDefs[24] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(39), PIXEL(6), PIXEL(44), PIXEL(48)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(39), PIXEL(6), PIXEL(44), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(28), PIXEL(14), PIXEL(35), PIXEL(42)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(28), PIXEL(14), PIXEL(35), PIXEL(42)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(37), -PIXEL(32), PIXEL(48), PIXEL(65)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(37), -PIXEL(32), PIXEL(48), PIXEL(65)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(30)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(6)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(4)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(2)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(66), PIXEL(8), -PIXEL(1), PIXEL(1)},
     },
};  // 0x08369A8C

// バスターを溜めるときの粒を出す位置 (ピクセル)
static const PixelCoords sOmegaZX_XChargeOffsets[5] = {
    {-25, -45},
    {-49, -22},
    {-64, 7  },
    {-49, 36 },
    {-25, 59 },
};  // 0x08369CCC

static const PixelCoords sPixelCoords[6] = {
    {0,   -48},
    {38,  -18},
    {38,  18 },
    {0,   54 },
    {-38, 18 },
    {-38, -18},
};  // 0x08369CF4
