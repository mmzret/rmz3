#include "angle.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"

// 最大 HP を上げるサイバーエルフ, 4 目盛り上げる (ミルピィ, エルピィ, シルピィ, レルピィ) か 2 倍にする (マーティナ)

typedef struct MaxHPElf {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 dest;      // 0xB4, 飛んでいく先 (HP ゲージの先端), unk_coord と同じ画面基準の座標
  Player* player;     // 0xBC
  u8 floatTimer;      // 0xC0, 上下にふわふわ揺れる周期 (0..31)
  u8 particleTimer;   // 0xC1, 飛んでいる間, 0 を過ぎるたびにキラキラを出して 32 に戻す
  u16 pad_c2;         // 0xC2
} MaxHPElf;
static_assert(sizeof(MaxHPElf) == sizeof(CyberElf));

typedef void (*MaxHPElfFunc)(MaxHPElf*);

static void MaxHPElf_Init(MaxHPElf* p);
static void MaxHPElf_Update(MaxHPElf* p);
static void MaxHPElf_Die(MaxHPElf* p);

const ElfRoutine gMaxHPElfRoutine = {
    [ENTITY_INIT] = (void*)MaxHPElf_Init,
    [ENTITY_UPDATE] = (void*)MaxHPElf_Update,
    [ENTITY_DIE] = (void*)MaxHPElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateMaxHPElf(Player* player, u8 variant, bool8 upgraded, u8 _) {
  MaxHPElf* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_MAX_HP);
    p->player = player;
    p->work[0] = variant, p->work[1] = upgraded;
  }
  return (Entity*)p;
}

static void MaxHPElf_Init(MaxHPElf* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  gPause = TRUE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(0));
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 0;
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  (p->dest).x = PIXEL(10);
  (p->dest).y = PIXEL(80);
  if (p->work[0] == MAX_HP_ELF_PLUS4) {
    (p->dest).y -= PIXEL(Player_GetBaseMaxHP(z) * 2);
  } else {
    (p->dest).y -= PIXEL(Player_GetBaseMaxHP(z));
  }
  UNK_COORD(p)->x = PIXEL(120) - (&CAM->pos)->x + p->pos.x;
  UNK_COORD(p)->y = PIXEL(80) - (&CAM->pos)->y + p->pos.y;
  p->particleTimer = 32;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  MaxHPElf_Update(p);
}

static void MaxHPElf_Mode0(MaxHPElf* p);
static void MaxHPElf_Mode1(MaxHPElf* p);
static void MaxHPElf_Mode2(MaxHPElf* p);

static void MaxHPElf_Update(MaxHPElf* p) {
  u8 idx;
  static const MaxHPElfFunc sMaxHPElfUpdates[3] = {
      MaxHPElf_Mode0,
      MaxHPElf_Mode1,
      MaxHPElf_Mode2,
  };  // 0x08371C80

  UpdateSpriteAnimation(p);
  (sMaxHPElfUpdates[p->mode[1]])(p);
  if (p->mode[0] == ENTITY_UPDATE) {
    p->pos.x = UNK_COORD(p)->x - PIXEL(120);
    p->pos.x += (&CAM->pos)->x;
    p->pos.y = UNK_COORD(p)->y - PIXEL(80);
    p->pos.y += (&CAM->pos)->y;
    idx = p->floatTimer;
    p->pos.y += SIN(idx << 3) << 2;
  }
}

static void MaxHPElf_Die(MaxHPElf* p) {
  gPause = FALSE;
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// HP ゲージの先端 (dest) まで飛んでいく, 2 ピクセル以内に着いたら次へ進む
static void MaxHPElf_Mode0(MaxHPElf* p) {
  s32 dx, dy;
  p->floatTimer = (p->floatTimer + 1) % 32;
  dx = p->dest.x - UNK_COORD(p)->x;
  dy = p->dest.y - UNK_COORD(p)->y;
  if ((-PIXEL(2) <= dx && dx <= PIXEL(2)) && (-PIXEL(2) <= dy && dy <= PIXEL(2)) && (dx * dx + dy * dy <= PIXEL(2) * PIXEL(2))) {
    p->mode[1]++;
    UNK_COORD(p)->x = p->dest.x;
    UNK_COORD(p)->y = p->dest.y;
  } else {
    s32 angle = CalcAngle(dx, dy);
    UNK_COORD(p)->x += COS(angle) * 2;
    UNK_COORD(p)->y += SIN(angle) * 2;
    if (--p->particleTimer == 0xFF) {
      CreateElfParticle(&p->pos, 0);
      p->particleTimer = 32;
    }
  }
}

static void MaxHPElf_Mode1(MaxHPElf* p) {
  if (p->mode[2] == 0) {
    p->link = CreateElfParticleRing(&p->pos, 0);
    p->mode[2]++;
  }
  if ((p->link)->mode[0] >= ENTITY_DIE) p->mode[1]++;
}

// 使ったエルフを記録して (フュージョン回数, 使用済みの印), 増えた分の HP を回復してから消える
static void MaxHPElf_Mode2(MaxHPElf* p) {
  u8 n;
  s16* hp;
  u8** flags;
  Player* z = p->player;
  if (p->work[0] == MAX_HP_ELF_PLUS4) {
    bool8 doubled;
    (ZERO_B4(z)->status).fusions += 3;
    doubled = Player_IsMaxHPDoubled(z);
    n = 4;
    if (doubled) n = 8;
  } else {
    (ZERO_B4(z)->status).fusions += 5;
    n = Player_GetMaxHP(z);
  }
  if ((gScore.total)->fusionCount < 99) (gScore.total)->fusionCount++;
  flags = &gElfFlags;
  (*flags)[ZERO_B4(z)->usingElf] |= ELF_FLAG_USED;
  hp = &(z->body).hp;
  *hp += n;
  if (Player_GetMaxHP(z) < *hp) *hp = Player_GetMaxHP(z);
  SET_ELF_ROUTINE(p, ENTITY_DIE);
  MaxHPElf_Die(p);
}
