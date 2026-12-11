#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "player.h"
#include "player/minigame.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/minigame.h"
#include "world.h"

// ミニゲームで操作するコピーエックス
// see src/game/minigame/copy_x.c

// コピーエックスの動き (mode[1]), CopyXMini_Update の 2 つの関数表の添字
enum CopyXMiniMode {
  COPYX_MINI_READY,           // 始まる前の待ち
  COPYX_MINI_STAND,           // 立っている, L / R ボタンで属性を切り替え, B ボタンで撃つ
  COPYX_MINI_CHANGE_ELEMENT,  // 属性を切り替える, mode[3] は L ボタンなら 0, R ボタンなら 1
  COPYX_MINI_SHOOT,           // 撃つ
};

Entity* CreateMinigameCopyXShot(Coords32* c1, Coords32* c2, u8 element);

static const HitboxDef sCopyXMiniHitboxDef;

static void CopyXMini_Init(Player*);
static void CopyXMini_Update(Player*);
static void CopyXMini_Die(Player*);

const PlayerRoutine gCopyXMiniRoutine = {
    [ENTITY_INIT] = (void*)CopyXMini_Init,
    [ENTITY_UPDATE] = (void*)CopyXMini_Update,
    [ENTITY_DIE] = (void*)CopyXMini_Die,
    [ENTITY_DISAPPEAR] = (void*)RemovePlayer,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreatePlayerCopyX(MinigameState* q, Coords32* c, u8 n) {
  Entity* p = Player_Alloc();
  if (p != NULL) {
    p->renderPrio = 16;
    INIT_PLAYER_ROUTINE(p, PLAYER_MINIGAME_COPY_X);
    p->pos = *c;
    p->work[0] = n;
    p->owner = (void*)q;
  }
  return p;
}

static void CopyXMini_Init(Player* p) {
  Coords32 c;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, TRUE);
  INIT_BODY(p, &sCopyXMiniHitboxDef, 32, NULL);
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
  SET_PLAYER_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;

  c = p->pos;
  (p->mg).copyx.elementIcons[1] = (MinigameVFXElement*)CreateMinigameVFXElement(p, &c, 0);
  (p->mg).copyx.elementIcons[0] = (MinigameVFXElement*)CreateMinigameVFXElement(p, &c, 1);
  (p->mg).copyx.elementIcons[2] = (MinigameVFXElement*)CreateMinigameVFXElement(p, &c, 2);
  (p->mg).copyx.life = 3;

  CopyXMini_Update(p);
}

static bool32 CopyXMini_Mode0Input(Player*);
static bool32 CopyXMini_Mode1Input(Player*);
static bool32 CopyXMini_Mode2Input(Player*);
static bool32 CopyXMini_Mode3Input(Player*);

static void CopyXMini_Mode0(Player*);
static void CopyXMini_Mode1(Player*);
static void CopyXMini_Mode2(Player*);
static void CopyXMini_Mode3(Player*);

#define STATE ((CopyXMinigameState*)p->owner)

static void CopyXMini_Update(Player* p) {
  static const PlayerBoolFunc sCopyXMiniUpdates1[4] = {
      CopyXMini_Mode0Input,
      CopyXMini_Mode1Input,
      CopyXMini_Mode2Input,
      CopyXMini_Mode3Input,
  };
  static const PlayerFunc sCopyXMiniUpdates2[4] = {
      CopyXMini_Mode0,
      CopyXMini_Mode1,
      CopyXMini_Mode2,
      CopyXMini_Mode3,
  };

  if (STATE->phase != 2) {
    (sCopyXMiniUpdates1[p->mode[1]])(p);
    (sCopyXMiniUpdates2[p->mode[1]])(p);
  }

  if ((p->mg).copyx.life != STATE->life) {
    (p->mg).copyx.life = STATE->life;
    if ((p->mg).copyx.life == 2) {
      PlaySound(SE_NOT_ALLOWED);
    } else if ((p->mg).copyx.life == 1) {
      PlaySound(SE_COPYX_RECOVER_VOICE);  // ﾓｳﾕﾙｻﾝ!
    } else if ((p->mg).copyx.life == 0) {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 19));
      UpdateSpriteAnimation(p);
      PlaySound(SE_COPYX_STUN);
    }
  } else if ((p->mg).copyx.life == 0) {
    UpdateSpriteAnimation(p);
  }
}

#undef STATE

static void CopyXMini_Die(Player* p) {}

static bool32 CopyXMini_Mode0Input(Player* _) { return TRUE; }

static void CopyXMini_Mode0(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 0));
      (p->mg).copyx.element = CXMG_FLAME;
      StartPaletteAnimation(PANIM_93, 640);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[1] = COPYX_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 CopyXMini_Mode1Input(Player* p) {
  if (((CopyXMinigameState*)p->owner)->phase == 1) {
    if (gInput[0].pressed & (R_BUTTON | L_BUTTON)) {
      p->mode[1] = COPYX_MINI_CHANGE_ELEMENT, p->mode[2] = 0;
      if (gInput[0].pressed & L_BUTTON) {
        p->mode[3] = 0;
      } else {
        p->mode[3] = 1;
      }
    }
    if (gInput[0].pressed & B_BUTTON) {
      p->mode[1] = COPYX_MINI_SHOOT, p->mode[2] = 0;
    }
  }
  return TRUE;
}

static void CopyXMini_Mode1(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static bool32 CopyXMini_Mode2Input(Player* p) {
  if ((p->mode[2] >= 2) && (gInput[0].pressed & B_BUTTON)) {
    p->mode[1] = COPYX_MINI_SHOOT, p->mode[2] = 0;
  }
  return TRUE;
}

// L ボタンなら炎→雷→氷→炎, R ボタンならその逆の順に属性を切り替え, 体の色と左上の属性アイコンも合わせて回す
static void CopyXMini_Mode2(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 20));
      PlaySound(SE_COPYX_MODE_CHANGE);
      p->work[2] = 10;
      if (p->mode[3] == 0) {
        if ((p->mg).copyx.element == CXMG_FLAME) {
          (p->mg).copyx.element = CXMG_THUNDER;
          RemovePaletteAnimation(PANIM_93);
          StartPaletteAnimation(PANIM_94, 640);
        } else if ((p->mg).copyx.element == CXMG_ICE) {
          (p->mg).copyx.element = CXMG_FLAME;
          RemovePaletteAnimation(PANIM_95);
          StartPaletteAnimation(PANIM_93, 640);
        } else if ((p->mg).copyx.element == CXMG_THUNDER) {
          (p->mg).copyx.element = CXMG_ICE;
          RemovePaletteAnimation(PANIM_94);
          StartPaletteAnimation(PANIM_95, 640);
        }
        (p->mg).copyx.elementIcons[1]->turn = 2;
        (p->mg).copyx.elementIcons[0]->turn = 2;
        (p->mg).copyx.elementIcons[2]->turn = 2;
      } else {
        if ((p->mg).copyx.element == CXMG_FLAME) {
          (p->mg).copyx.element = CXMG_ICE;
          RemovePaletteAnimation(PANIM_93);
          StartPaletteAnimation(PANIM_95, 640);
        } else if ((p->mg).copyx.element == CXMG_ICE) {
          (p->mg).copyx.element = CXMG_THUNDER;
          RemovePaletteAnimation(PANIM_95);
          StartPaletteAnimation(PANIM_94, 640);
        } else if ((p->mg).copyx.element == CXMG_THUNDER) {
          (p->mg).copyx.element = CXMG_FLAME;
          RemovePaletteAnimation(PANIM_94);
          StartPaletteAnimation(PANIM_93, 640);
        }
        (p->mg).copyx.elementIcons[1]->turn = 1;
        (p->mg).copyx.elementIcons[0]->turn = 1;
        (p->mg).copyx.elementIcons[2]->turn = 1;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      _FUN_0801779c(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 10;
        p->mode[2]++;
      } else if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      _FUN_0801779c(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 10;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      _FUN_0801779c(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[1] = COPYX_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 CopyXMini_Mode3Input(Player* p) {
  if (p->mode[2] >= 5) {
    if (gInput[0].pressed & (R_BUTTON | L_BUTTON)) {
      p->mode[1] = COPYX_MINI_CHANGE_ELEMENT, p->mode[2] = 0;
      if (gInput[0].pressed & L_BUTTON) {
        p->mode[3] = 0;
      } else {
        p->mode[3] = 1;
      }
    }
    if (gInput[0].pressed & B_BUTTON) {
      p->mode[1] = COPYX_MINI_SHOOT, p->mode[2] = 2;
    }
  }
  return TRUE;
}

static void CopyXMini_Mode3(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      Coords32 coords;
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 3));
      if ((p->mg).copyx.element == CXMG_FLAME) {
        PlaySound(SE_HANU_TAILFIRE_SE);
      } else if ((p->mg).copyx.element == CXMG_THUNDER) {
        PlaySound(SE_COPYX_ELECSHOT);
      } else if ((p->mg).copyx.element == CXMG_ICE) {
        PlaySound(SE_ICE_40);
      } else {
        PlaySound(SE_HANU_TAILFIRE_SE);
      }
      coords = p->pos;
      coords.x += PIXEL(22);
      coords.y -= PIXEL(22);
      CreateMinigameCopyXShot(&coords, &p->pos, (p->mg).copyx.element);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = COPYX_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
  }
}

static const HitboxDef sCopyXMiniHitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ALLY,
  attr : {hurtMask : 0xFFFFFFFF},
  hitzone : 0x01,
  hardness : METAL,
  remaining : 0,
  layer : {noDamage : 0xFFFFFFFF},
  range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
};
