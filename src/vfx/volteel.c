#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"

// ボルティールの尻尾と電撃

// Entity.work[1]
enum {
  VOLTEEL_BODY = 0,      // ボルティール本体の 1 コマ (CM165_VOLTEEL), 呼び出し元なし
  VOLTEEL_SPARK_CHASER,  // 壁から出てきて電撃の玉を撃つ尻尾の先の電極 (CM166_VOLTEEL_TAIL, Volteel_SparkChaser)
};

static void VolteelVFX_Init(VFX*);
static void VolteelVFX_Update(VFX*);
static void VolteelVFX_Die(VFX*);

const VFXRoutine gVolteelVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)VolteelVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)VolteelVFX_Update,
    [ENTITY_DIE] = (VFXFunc)VolteelVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

VFX* Unused_CreateVolteelBody(Entity* e, Coords32* c, u8 kind) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_VOLTEEL);
    p->work[0] = kind, p->work[1] = VOLTEEL_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = e;
  }
  return p;
}

VFX* CreateVolteelSparkChaser(Entity* e, Coords32* c, u8 wall) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_VOLTEEL);
    p->work[0] = wall, p->work[1] = VOLTEEL_SPARK_CHASER;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = e;
  }
  return p;
}

static void VolteelVFX_Init(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = PIXEL(1) / 2;  // 右
  } else {
    SET_FACING(p, TRUE);
    VELOCITY(p)->x = -PIXEL(1) / 2;  // 左
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == VOLTEEL_BODY) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }
  VolteelVFX_Update(p);
}

struct VolteelProjectile* CreateVolteelThunderBall(Entity* q, Coords32* c);
static void VolteelVFX_UpdateSparkChaser(VFX*);
static void VolteelVFX_UpdateBody(VFX*);

static void VolteelVFX_Update(VFX* p) {
  static const VFXFunc sVolteelVFXModes[2] = {
      VolteelVFX_UpdateSparkChaser,
      VolteelVFX_UpdateBody,
  };  // 0x0836EDB8
  (sVolteelVFXModes[p->mode[1]])(p);
}

static void VolteelVFX_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// work[0] の壁 (0 天井, 1 右, 2 床, 3 左, CreateVolteelSparkChaser の wall) から出てきて部屋の内側へ電撃の玉を撃ち, 引っ込んで消える, ボルティールが倒れたら爆発して消える
static void VolteelVFX_UpdateSparkChaser(VFX* p) {
  if ((p->owner)->mode[0] > ENTITY_UPDATE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->spr.oam.priority = 3;
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 5));
        SET_YFLIP(p, FALSE);
      } else if (p->work[0] == 1) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 2));
        SET_FACING(p, FALSE);
      } else if (p->work[0] == 2) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 5));
        SET_YFLIP(p, TRUE);
      } else {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 2));
        SET_FACING(p, TRUE);
      }
      PlaySound(MUS_DUMMY);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 10;
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 6));
      } else if (p->work[0] == 1) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 3));
      } else if (p->work[0] == 2) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 6));
      } else {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 3));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 4: {
      Coords32 c;
      if (p->work[0] == 0) {
        c.x = 0, c.y = PIXEL(32);
      } else if (p->work[0] == 1) {
        c.x = -PIXEL(32), c.y = 0;
      } else if (p->work[0] == 2) {
        c.x = 0, c.y = -PIXEL(32);
      } else {
        c.x = PIXEL(32), c.y = 0;
      }
      c.x += p->pos.x;
      c.y += p->pos.y;
      CreateVolteelThunderBall(p->owner, &c);
      PlaySound(SE_VOLTEEL_SPARK_CHASER_2);
      UpdateSpriteAnimation(p);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 6: {
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 7));
      } else if (p->work[0] == 1) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 4));
      } else if (p->work[0] == 2) {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 7));
      } else {
        SetSpriteAnimation(p, MOTION(CM166_VOLTEEL_TAIL, 4));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// ボルティールの横 12 ピクセルへ寄っていき, 表示をボルティールに合わせ, スクリプトの合図で爆発して消える
static void VolteelVFX_UpdateBody(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 5));
      p->work[2] = 30;
      if (VELOCITY(p)->x > 0) {
        UNK_COORD(p)->x = ((p->owner)->pos).x + PIXEL(12);
      } else {
        UNK_COORD(p)->x = ((p->owner)->pos).x - PIXEL(12);
      }
      VELOCITY(p)->y = 0x80;
      UNK_COORD(p)->y = ((p->owner)->pos).y + PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += ((UNK_COORD(p)->x - p->pos.x) << 4) >> 8;
      p->pos.y += ((UNK_COORD(p)->y - p->pos.y) << 4) >> 8;
      UpdateSpriteAnimation(p);
      if ((p->owner)->flags & DISPLAY) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      break;
    }
    case 2: {
      if (((p->owner)->actor)->signals & (1 << 7)) {
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}
