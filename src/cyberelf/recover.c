#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "score.h"
#include "vfx.h"

// HP を回復するサイバーエルフ (ELF_CURIPH など), ゼロの周りを回ってから回復量を足して消える

typedef struct RecoverElf {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  u8 orbitTimer;      // 0xB8, ゼロの周りを回る位相 (0..15)
  u8 particleTimer;   // 0xB9, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u8 moveAngle;       // 0xBA, offset を動かす向き
  u8 unk_bb;          // 0xBB
  Coords32 offset;    // 0xBC, unk_coord からのずれ, 目標の位置に向かって動かす
} RecoverElf;
static_assert(sizeof(RecoverElf) == sizeof(CyberElf));

typedef void (*RecoverElfFunc)(RecoverElf*);

bool8 CyberElf_MoveOffsetToward(Coords32* offset, Coords32* base, Coords32* target, u8* angle, s16 speed);

static void RecoverElf_Init(RecoverElf* p);
void RecoverElf_Update(RecoverElf* p);
void RecoverElf_Die(RecoverElf* p);

const ElfRoutine gRecoverElfRoutine = {
    [ENTITY_INIT] = (void*)RecoverElf_Init,
    [ENTITY_UPDATE] = (void*)RecoverElf_Update,
    [ENTITY_DIE] = (void*)RecoverElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateRecoverElf(Player* player, u8 variant, bool8 upgraded, u8 _) {
  RecoverElf* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_RECOVER);
    p->player = player;
    p->work[0] = variant, p->work[1] = upgraded;
  }
  return (Entity*)p;
}

static void RecoverElf_Init(RecoverElf* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  gPause = TRUE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(0));
  SET_FACING_2(p, FALSE);
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  (&p->offset)->x = 0;
  (&p->offset)->y = 0;
  p->orbitTimer = 0;
  p->particleTimer = 32;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  RecoverElf_Update(p);
}

void RecoverElf_Mode0(RecoverElf* p);
void RecoverElf_Mode1(RecoverElf* p);
void RecoverElf_Mode2(RecoverElf* p);
void RecoverElf_Mode3(RecoverElf* p);
void RecoverElf_Mode4(RecoverElf* p);
void RecoverElf_Mode5(RecoverElf* p);

const RecoverElfFunc sRecoverElfUpdates[6] = {
    RecoverElf_Mode0,
    RecoverElf_Mode1,
    RecoverElf_Mode2,
    RecoverElf_Mode3,
    RecoverElf_Mode4,
    RecoverElf_Mode5,
};  // 0x08371CA0

// ゼロの体の周りを回る, 奥側にいる間はゼロより先に描く
void RecoverElf_Update(RecoverElf* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  s32 t, dx;
  UpdateSpriteAnimation(p);
  UNK_COORD(p)->x = z->pos.x + r.x;
  UNK_COORD(p)->y = z->pos.y + r.y;
  (sRecoverElfUpdates[p->mode[1]])(p);
  t = p->orbitTimer;
  if (p->mode[1] < 4) {
    t++;
    t %= 16;
    p->orbitTimer = t;
  }
  t <<= 4;
  dx = SIN(t) * 20;
  p->pos.x = (&p->offset)->x + dx + UNK_COORD(p)->x;
  p->pos.y = (&p->offset)->y + UNK_COORD(p)->y;
  p->renderPrio = (((t + 0x40) & 0xFF) > 0x7F) ? 0x11 : 0x10;
  if (p->mode[1] < 5) {
    if (--p->particleTimer == 0xFF) {
      CreateElfParticle(&p->pos, 0);
      p->particleTimer = 32;
    }
  }
}

// 使ったエルフを記録して (使用済みの印, フュージョン回数) 消える
void RecoverElf_Die(RecoverElf* p) {
  u8** flags;
  Player* z = p->player;
  gPause = FALSE;
  flags = &gElfFlags;
  (*flags)[ZERO_B4(z)->usingElf] |= ELF_FLAG_USED;
  (ZERO_B4(z)->status).fusions += 1;
  if ((gScore.total)->fusionCount < 99) (gScore.total)->fusionCount++;
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// ゼロの座標へ向かい, 着いたら次の目標へ進む
void RecoverElf_Mode0(RecoverElf* p) {
  Coords32 target;
  Player* z = p->player;
  target.x = z->pos.x;
  target.y = z->pos.y;
  if (CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(0.625))) p->mode[1]++;
}

// ゼロの当たり判定の上端へ向かい, 着いたら次の目標へ進む
void RecoverElf_Mode1(RecoverElf* p) {
  Coords32 target;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  target.x = z->pos.x;
  target.y = z->pos.y + r.y;
  if (CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(0.625))) p->mode[1]++;
}

// ゼロの座標から当たり判定の高さだけ上へ向かい, 着いたら次へ進む
void RecoverElf_Mode2(RecoverElf* p) {
  Coords32 target;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  target.x = z->pos.x;
  target.y = z->pos.y - r.h;
  if (CyberElf_MoveOffsetToward(&p->offset, UNK_COORD(p), &target, &p->moveAngle, PIXEL(0.625))) p->mode[1]++;
}

// 回る位相が 0 に戻るまで待つ
void RecoverElf_Mode3(RecoverElf* p) {
  if (p->orbitTimer == 0) p->mode[1]++;
}

// 消えるエフェクトを出して姿を消し, エフェクトが終わるのを待つ
void RecoverElf_Mode4(RecoverElf* p) {
  if (p->mode[2] == 0) {
    p->link = CreateElfParticleRing(&p->pos, 0);
    p->flags &= ~DISPLAY;
    p->mode[2]++;
  }
  if ((p->link)->mode[0] >= ENTITY_DIE) p->mode[1]++;
}

// エルフの育ち具合に応じて回復量を足し, 一番育ったものは空いているサブタンクも 1 つ満タンにして消える
void RecoverElf_Mode5(RecoverElf* p) {
  Player* z = p->player;
  switch (p->work[0] + p->work[1]) {
    case 0: {
      gLifeRecoverAmount += 32;
      break;
    }
    case 1: {
      gLifeRecoverAmount += 64;
      break;
    }
    case 2: {
      gLifeRecoverAmount += 256;
      break;
    }
    case 3: {
      u8 i;
      gLifeRecoverAmount += 256;
      for (i = 0; i < 4; i++) {
        if ((ZERO_B4(z)->status).subtankHP[i] < 32) {
          (ZERO_B4(z)->status).subtankHP[i] = 32;
          ZERO_B4(z)->subtankFilledFrame = 2;
          break;
        }
      }
      break;
    }
  }
  SET_ELF_ROUTINE(p, ENTITY_DIE);
  RecoverElf_Die(p);
}
