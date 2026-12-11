#include "boss/anubis.h"

#include "entity_pool.h"
#include "global.h"
#include "palette_animation.h"
#include "vfx.h"

// アヌビステップ戦の VFX (棺, 砂柱, 召喚したパンテオンゾンビの部品など)

// Entity.work[0]
enum {
  ANUBIS_COFFIN = 0,         // 棺の前後の板 (OM075_ANUBIS_COFFIN anim 0, 1), 2 つ 1 組で出す (Anubis_Appear)
  ANUBIS_COFFIN_MAGNET,      // 棺が開閉するときに板の間に出る演出 (AnubisCoffin_Mode1, ANUBIS_COFFIN)
  ANUBIS_SAND,               // 砂柱 (引数が 0) か砂しぶき (0 以外) (AnubisRod, AnubisCoffin, PantheonZombie_Mode2, ANUBIS_ZOMBIE_*)
  ANUBIS_ZOMBIE_PARTS,       // パンテオンゾンビの部品, 3 つ 1 組で出す (PantheonZombie_Death1, PantheonZombie_Mode2)
  ANUBIS_ZOMBIE_SPIN_PARTS,  // 回転させて表示するパンテオンゾンビの部品 (EnableSpriteAnimation_Rotatable), 6 つ 1 組で出す (PantheonZombie_Death0)
};

static void AnubisVFX_Init(VFX*);
static void AnubisVFX_Update(VFX*);
static void AnubisVFX_Die(VFX*);

const VFXRoutine gAnubisVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)AnubisVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)AnubisVFX_Update,
    [ENTITY_DIE] = (VFXFunc)AnubisVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreateAnubisCoffinMagnet(Entity* e) {
  void* q = e->link;
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ANUBIS);
    p->work[0] = ANUBIS_COFFIN_MAGNET;
    p->owner = (void*)e;
    p->link = q;
  }
}

void CreateAnubisCoffinHalves(Entity* e) {
  s32 i;
  void* q = NULL;
  for (i = 0; i < 2; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ANUBIS);
      p->work[0] = ANUBIS_COFFIN;
      p->work[2] = i;
      p->owner = (void*)e;
      p->link = q;
      q = (void*)p;
    }
  }
}

void CreateAnubisSand(s32 x, s32 y, u8 kind) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ANUBIS);
    p->work[0] = ANUBIS_SAND, p->work[2] = kind;
    p->pos.x = x, p->pos.y = y;
  }
}

void CreateAnubisZombieParts(s32 x, s32 y, bool8 fallToSand) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ANUBIS);
      p->work[0] = ANUBIS_ZOMBIE_PARTS;
      p->work[2] = i;
      p->work[3] = fallToSand;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = x - PIXEL(8);
      p->pos.x += RANDOM(gRng) & 0xFFF;
      p->pos.y = y;
    }
  }
}

void CreateAnubisZombieSpinParts(s32 x, s32 y, u8 n) {
  s32 i;
  for (i = 0; i < 6; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_ANUBIS);
      p->work[0] = ANUBIS_ZOMBIE_SPIN_PARTS;
      p->work[2] = i;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = x - PIXEL(8);
      p->pos.x += RANDOM(gRng) & 0xFFF;
      p->pos.y = y;
    }
  }
}

static const u8 sAnubisVFXInitModes[];
static const MotionID sAnubisVFXZombieMotions[3];

static void AnubisVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sAnubisVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  AnubisVFX_Update(p);
}

static void AnubisVFX_UpdateCoffin(VFX*);
static void AnubisVFX_UpdateCoffinOpen(VFX*);
static void AnubisVFX_UpdateCoffinMagnet(VFX*);
static void AnubisVFX_UpdateSand(VFX*);
static void AnubisVFX_UpdateZombieParts(VFX*);
static void AnubisVFX_UpdateZombieSpinParts(VFX*);

static void AnubisVFX_Update(VFX* p) {
  static const VFXFunc sAnubisVFXModes[6] = {
      AnubisVFX_UpdateCoffin,
      AnubisVFX_UpdateCoffinOpen,
      AnubisVFX_UpdateCoffinMagnet,
      AnubisVFX_UpdateSand,
      AnubisVFX_UpdateZombieParts,
      AnubisVFX_UpdateZombieSpinParts,
  };  // 0x0836F0F4
  (sAnubisVFXModes[p->mode[1]])(p);
}

static void AnubisVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// アヌビスに付いて棺の板を並べ, ANUBIS_OPEN_COFFIN の合図で開く mode へ移る
static void AnubisVFX_UpdateCoffin(VFX* p) {
  Anubis* anubis = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[2] != 0) {
        p->renderPrio = 26;
        SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 1));
      } else {
        p->renderPrio = 22;
        SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 0));
        StartPaletteAnimation(PANIM_70, (GetEntityPaletteID(p) << 5) | 0x200);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(plus-minus-n)
      p->pos.x = anubis->pos.x - PIXEL(3);
      p->pos.x += p->work[2] * PIXEL(6);
      p->pos.y = anubis->pos.y;
      if (anubis->signals & ANUBIS_OPEN_COFFIN) {
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      StepPaletteAnimation(PANIM_70);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 棺の板を左右へ開いて昇らせ, また閉じてから昇って消える, その間は右の板から板の間の演出を出す
static void AnubisVFX_UpdateCoffinOpen(VFX* p) {
  Entity* q = p->link;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_80);
      RemovePaletteAnimation(PANIM_70);
      StartPaletteAnimation(PANIM_71, (GetEntityPaletteID(p) << 5) | 0x200);
      p->pos.x -= PIXEL(10);
      p->pos.x += p->work[2] * PIXEL(20);
      p->work[3] = 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      if ((p->work[2] != 0) && ((p->work[3] % 4) == 0)) {
        CreateAnubisCoffinMagnet((Entity*)p);
      }
      StepPaletteAnimation(PANIM_71);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * 128 - 64;
      p->work[3] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->work[2] != 0) && ((p->work[3] % 4) == 0)) {
        CreateAnubisCoffinMagnet((Entity*)p);
      }
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      StepPaletteAnimation(PANIM_71);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[3] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->work[2] != 0) && ((p->work[3] % 4) == 0)) {
        CreateAnubisCoffinMagnet((Entity*)p);
      }
      p->pos.y -= 192;
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      StepPaletteAnimation(PANIM_71);
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      s32 speed;
      // FAKEMATCH(plus-minus-n)
      speed = 117;
      speed -= p->work[2] * 234;
      VELOCITY(p)->x = speed;
      p->work[3] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if ((p->work[2] != 0) && ((p->work[3] % 4) == 0) && (p->pos.x - q->pos.x > PIXEL(32))) {
        CreateAnubisCoffinMagnet((Entity*)p);
      }
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      StepPaletteAnimation(PANIM_71);
      UpdateSpriteAnimation(p);
      break;
    }
    case 8: {
      p->work[3] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      StepPaletteAnimation(PANIM_71);
      UpdateSpriteAnimation(p);
      p->pos.y -= 192;
      if (--p->work[3] == 0) {
        RemovePaletteAnimation(PANIM_71);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 棺の左右の板のどちらかから点滅しながら反対の板へ流れ, 着いたら消える
static void AnubisVFX_UpdateCoffinMagnet(VFX* p) {
  Entity* right = p->owner;
  Entity* left = p->link;
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = 0;
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->y = -PIXEL(24);
      UNK_COORD(p)->y += RANDOM(gRng) % PIXEL(48);
      if (RANDOM(gRng) & 1) {
        p->renderPrio = 23;
      } else {
        p->renderPrio = 25;
      }
      p->work[3] = RANDOM(gRng) & 1;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = -PIXEL(2);
      VELOCITY(p)->x -= RANDOM(gRng) & 0x1FF;
      if (p->work[3] != 0) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
      }
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0) {
        UNK_COORD(p)->x += VELOCITY(p)->x;
        p->pos.x = right->pos.x + UNK_COORD(p)->x;
        p->pos.y = right->pos.y + UNK_COORD(p)->y;
        if (p->pos.x < left->pos.x) {
          p->pos.x = left->pos.x;
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      } else {
        UNK_COORD(p)->x += VELOCITY(p)->x;
        p->pos.x = left->pos.x + UNK_COORD(p)->x;
        p->pos.y = left->pos.y + UNK_COORD(p)->y;
        if (p->pos.x > right->pos.x) {
          p->pos.x = right->pos.x;
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

static void AnubisVFX_UpdateSand(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[2] != 0) {
        SetSpriteAnimation(p, MOTION(OM074_ANUBIS_SAND, 1));
      } else {
        SetSpriteAnimation(p, MOTION(OM074_ANUBIS_SAND, 0));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// work[3] が 0 なら砂から跳ね上がって落ち始めたら消え, 0 以外なら落ちて地面に着いたら砂しぶきを出して消える
static void AnubisVFX_UpdateZombieParts(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->spr.oam.priority = 3;
      SetSpriteAnimation(p, sAnubisVFXZombieMotions[p->work[2]]);
      if (p->work[3] != 0) {
        VELOCITY(p)->y = 0;
      } else {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->y = -PIXEL(4.5);
        VELOCITY(p)->y -= RANDOM(gRng) & 0xFF;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] != 0) {
        if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
          CreateAnubisSand(p->pos.x, p->pos.y, 1);
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      } else if (VELOCITY(p)->y > 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 部品 0〜2 と 3〜5 で逆向きに回しながら点滅して落ち, 地面に着いたら砂しぶきを出して消える
static void AnubisVFX_UpdateZombieSpinParts(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 5) + p->work[2]);
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = p->work[2] * 128 - PIXEL(2);
      VELOCITY(p)->x += RANDOM(gRng) & 0xFF;
      VELOCITY(p)->y = -PIXEL(3.5);
      VELOCITY(p)->y -= RANDOM(gRng) & 0xFF;
      p->work[3] = 0;
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = RANDOM(gRng) % 3 + 1;
      UNK_COORD(p)->x -= UNK_COORD(p)->x * (((p->work[2] / 3) ^ 1) << 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        CreateAnubisSand(p->pos.x, p->pos.y, 1);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p->work[3] += UNK_COORD(p)->x;
      p->angle = p->work[3];
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const u8 sAnubisVFXInitModes[5] = {
    [ANUBIS_COFFIN] = 0,
    [ANUBIS_COFFIN_MAGNET] = 2,
    [ANUBIS_SAND] = 3,
    [ANUBIS_ZOMBIE_PARTS] = 4,
    [ANUBIS_ZOMBIE_SPIN_PARTS] = 5,
};

static const MotionID sAnubisVFXZombieMotions[3] = {
    MOTION(OM076_PANTHEON_ZOMBIE, 5),
    MOTION(OM076_PANTHEON_ZOMBIE, 10),
    MOTION(OM076_PANTHEON_ZOMBIE, 9),
};  // 0x0836F112
