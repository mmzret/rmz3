#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// ハヌマシーンが投げる爆弾, 跳ねて転がり, ゼロに当たるとくっつき, fuse が 0 になると爆発する
typedef struct HanumachineObj {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 stickX;         // 0xB4, ゼロにくっついたときのゼロからの X のずれ
  s32 stickY;         // 0xB8, ゼロにくっついたときのゼロからの Y のずれ
  bool8 zeroXflip;    // 0xBC, くっついたときのゼロの向き, ゼロが振り向くと stickX を反対にする
  bool8 unk_bd;       // 0xBD, 爆発の当たり判定を選ぶ
  u8 unk_be[2];       // 0xBE
  u16 fuse;           // 0xC0, 爆発までの残りフレーム
  u8 unk_c2[2];       // 0xC2
} HanumachineObj;
static_assert(sizeof(HanumachineObj) == sizeof(Enemy));

typedef void (*HanumachineObjFunc)(HanumachineObj*);

void HanumachineObj_Init(HanumachineObj* p);
void HanumachineObj_Update(HanumachineObj* p);
void HanumachineObj_Die(HanumachineObj* p);

const EnemyRoutine gHanumachineObjRoutine = {
    [ENTITY_INIT] = (void*)HanumachineObj_Init,
    [ENTITY_UPDATE] = (void*)HanumachineObj_Update,
    [ENTITY_DIE] = (void*)HanumachineObj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void HanumachineObj_Mode0(HanumachineObj* p);
void HanumachineObj_Mode1(HanumachineObj* p);
void HanumachineObj_Mode2(HanumachineObj* p);
void HanumachineObj_Mode3(HanumachineObj* p);
void HanumachineObj_Mode4(HanumachineObj* p);
void HanumachineObj_Mode5(HanumachineObj* p);
void HanumachineObj_Mode6(HanumachineObj* p);
void HanumachineObj_Mode7(HanumachineObj* p);

static const HanumachineObjFunc sHanumachineObjUpdates[8] = {
    HanumachineObj_Mode0,
    HanumachineObj_Mode1,
    HanumachineObj_Mode2,
    HanumachineObj_Mode3,
    HanumachineObj_Mode4,
    HanumachineObj_Mode5,
    HanumachineObj_Mode6,
    HanumachineObj_Mode7,
};

static const HitboxDef sHanumachineObjHitboxDefs[6] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(26), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 0,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(26), PIXEL(28)},
     },
};

// ハヌマシーンが投げる爆弾を作る, n 番目ほど遠くへ転がる
void CreateHanumachineBomb(Entity* parent, u8 n, u8 xflip) {
  HanumachineObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HANUMACHINE_OBJ);
    p->owner = parent;
    SET_FACING(p, xflip);
    p->work[0] = n;
    p->work[1] = 0;
  }
}

// ハヌマシーンの手元に向きに合わせて出し, 当たり判定と導火線を付けて最初の更新をする
void HanumachineObj_Init(HanumachineObj* p) {
  Entity* parent = p->owner;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Affine2(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 3));
  INIT_BODY(p, sHanumachineObjHitboxDefs, 8, NULL);
  if (p->flags & X_FLIP) {
    p->pos.x = parent->pos.x + PIXEL(22);
    VELOCITY(p)->x = PIXEL(4);
  } else {
    p->pos.x = parent->pos.x - PIXEL(22);
    VELOCITY(p)->x = -PIXEL(4);
  }
  p->pos.y = parent->pos.y - PIXEL(15);
  p->fuse = 600;
  p->unk_bd = FALSE;
  VELOCITY(p)->y = 0;
  (p->spr).mag.x = 64;
  (p->spr).mag.y = 64;
  HanumachineObj_Update(p);
}

// 導火線が尽きたら爆発し, リコイルロッドで押されたら弾かれ, 倒されたら煙を出して消える, 残り 60 フレームからは点滅する
// 保留: 命令数は一致, 最後の導火線の点滅で, 原典は減らした値を切り詰めずに & 3 するが, こちらは切り詰めた値を使う (レジスタ 2 つの割当違い)
// --p->fuse を if に直接書く, 文を分ける, u16 / u32 / s32 の変数に受ける, 内側で読み直すのは試済, p->fuse-- と if (--p->fuse < 60) のどちらでも内側の % 4 は p->fuse をメモリから読み直す (112 命令)
NON_MATCH void HanumachineObj_Update(HanumachineObj* p) {
#ifdef NONMATCHING_C
  u16 fuse;
  if (p->fuse == 0) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(8);
    PlaySound(SE_ENEMY_EXPLODE);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    if (p->unk_bd) {
      Hitbox_SetDefs(&p->body, &sHanumachineObjHitboxDefs[5]);
    } else {
      Hitbox_SetDefs(&p->body, &sHanumachineObjHitboxDefs[3]);
    }
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    HanumachineObj_Die(p);
    return;
  }
  if (p->mode[1] != 7) {
    if (((p->body).status & (BODY_STATUS_WHITE | BODY_STATUS_RECOILED)) == (BODY_STATUS_WHITE | BODY_STATUS_RECOILED)) {
      p->mode[1] = 7, p->mode[2] = 0;
    }
  }
  if (p->mode[1] == 7) {
    HanumachineObj_Mode7(p);
    return;
  }
  if ((p->body).status & BODY_STATUS_DEAD) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(8);
    PlaySound(SE_ENEMY_EXPLODE);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    HanumachineObj_Die(p);
    return;
  }
  (sHanumachineObjUpdates[p->mode[1]])(p);
  fuse = --p->fuse;
  if (fuse < 60) {
    if (fuse % 4 < 2) {
      PaintEntityWhite((Entity*)p);
    } else {
      UpdateEntityPaletteID((Entity*)p);
    }
  }
#else
  INCFUNC("asm/func/HanumachineObj_Update.inc");
#endif
}

// 姿を消して消える
void HanumachineObj_Die(HanumachineObj* p) {
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 前へ飛び, 決まったフレームが経つか壁に当たったら跳ねるモードへ
void HanumachineObj_Mode0(HanumachineObj* p) {
  s32 ofs;
  if (p->mode[2] == 0) {
    p->work[2] = p->work[0] * 8 + 2;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  ofs = (p->flags & X_FLIP) ? PIXEL(10) : -PIXEL(10);
  if (p->work[2]-- == 0 || Collision_GetAttrAt(p->pos.x + ofs, p->pos.y)) {
    p->mode[1] = 1;
    p->mode[2] = 0;
  }
}

// 跳ね上がりながら大きくなり, 落ち始めたら落ちるモードへ
void HanumachineObj_Mode1(HanumachineObj* p) {
  if (p->mode[2] == 0) {
    VELOCITY(p)->y = -PIXEL(3);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if ((p->spr).mag.x < 256) {
    (p->spr).mag.x += 16;
    (p->spr).mag.y += 16;
  }
  if (VELOCITY(p)->y > 0) {
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// 床に着いて 16 フレームしたら転がるモードへ, 床がなくなったら落ちるモードへ
void HanumachineObj_Mode2(HanumachineObj* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 2));
    p->work[2] = 16;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + 1)) {
    p->mode[1] = 6, p->mode[2] = 0;
  } else if (p->work[2]-- == 0) {
    p->mode[1] = 3;
    p->mode[2] = 0;
  }
}

// ゼロの方へ跳ねながら転がり, 壁で向きを変え, ゼロに当たったらくっつくモードへ
void HanumachineObj_Mode3(HanumachineObj* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 3));
    SET_FACING(p, p->pos.x < pZero2->pos.x);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(1.5);
    } else {
      VELOCITY(p)->x = -PIXEL(1.5);
    }
    VELOCITY(p)->y = -PIXEL(3);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if ((p->body).status & BODY_STATUS_HIT) {
    p->mode[1] = 4, p->mode[2] = 0;
    return;
  }
  if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y)) {
    VELOCITY(p)->x = -VELOCITY(p)->x;
    SET_FACING(p, !(p->flags & X_FLIP));
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// ゼロにくっついて一緒に動き, 連打で振りほどかれるかゼロが倒れたら離れるモードへ
void HanumachineObj_Mode4(HanumachineObj* p) {
  u8 flip;
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 4));
    (p->spr).oam.priority = 1;
    p->work[2] = 0;
    p->stickX = p->pos.x - pZero2->pos.x;
    p->stickY = -PIXEL(8) - (RANDOM(gRng) & 0x7FF);
    p->zeroXflip = (pZero2->flags >> 4) & 1;
    p->fuse = 60;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  flip = p->zeroXflip;
  if (flip == ((pZero2->flags >> 4) & 1)) {
    p->pos.x = pZero2->pos.x + p->stickX;
  } else {
    p->pos.x = pZero2->pos.x - p->stickX;
  }
  p->pos.y = pZero2->pos.y + p->stickY;
  SET_FACING(p, p->pos.x < pZero2->pos.x);
  if (pZero2 != NULL) {
    p->work[2] += Player_CountButtonMashing(pZero2);
    if (p->work[2] > 24 || ((pZero2->body).status & BODY_STATUS_DEAD) || (pZero2->body).hp == 0) {
      p->mode[1] = 5, p->mode[2] = 0;
    }
  } else {
    p->mode[1] = 5, p->mode[2] = 0;
  }
}

// ゼロから振りほどかれて跳ね, 床に着いたら止まるモードへ
void HanumachineObj_Mode5(HanumachineObj* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 3));
    (p->spr).oam.priority = 2;
    Hitbox_SetDefs(&p->body, &sHanumachineObjHitboxDefs[2]);
    SET_FACING(p, !(p->flags & X_FLIP));
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(1.5);
    } else {
      VELOCITY(p)->x = -PIXEL(1.5);
    }
    VELOCITY(p)->y = -PIXEL(3);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y)) {
    VELOCITY(p)->x = -VELOCITY(p)->x;
    SET_FACING(p, !(p->flags & X_FLIP));
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 落ちて床に着いたら止まるモードへ
void HanumachineObj_Mode6(HanumachineObj* p) {
  if (p->mode[2] == 0) {
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 3));
    Hitbox_SetDefs(&p->body, &sHanumachineObjHitboxDefs[1]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// リコイルロッドで弾かれ, ゼロと反対へ飛んで, 何かに当たったら爆発させる
void HanumachineObj_Mode7(HanumachineObj* p) {
  if (p->mode[2] == 0) {
    s32 len;
    SetSpriteAnimation(p, MOTION(OM106_HANUMACHINE_OBJ, 3));
    VELOCITY(p)->x = p->pos.x - pZero2->pos.x;
    VELOCITY(p)->y = (p->pos.y - pZero2->pos.y) - PIXEL(24);
    len = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
    len += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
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
    p->unk_bd = TRUE;
    Hitbox_SetDefs(&p->body, &sHanumachineObjHitboxDefs[4]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (((p->body).status & BODY_STATUS_HIT) || Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y) || Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y - PIXEL(16))) {
    p->fuse = 0;
  }
}
