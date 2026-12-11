#include "cyberelf.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "messages.h"
#include "mod.h"
#include "msg_window.h"
#include "solid.h"
#include "system_data.h"
#include "trig.h"
#include "world_collision.h"

// "改造カード"でレジスタンスベースに出現するサイバーエルフ
enum {
  MOD_ELF_ELPIZO = 0,  // エルピス
  MOD_ELF_PHANTOM,     // ファントム
};

typedef struct {
  HITBOX_ENTITY_HDR;     // 0x00
  Coords32 floatCenter;  // 0xB4, 上下に浮かぶ動きの中心
  u8 unk_bc[8];          // 0xBC
} ModElf;
static_assert(sizeof(ModElf) == sizeof(Solid));

static const HitboxDef sModElfHitboxDef;

static void ModElf_Init(ModElf*);
static void ModElf_Update(ModElf*);
static void ModElf_Die(ModElf*);

const SolidRoutine gModElfRoutine = {
    [ENTITY_INIT] = (void*)ModElf_Init,
    [ENTITY_UPDATE] = (void*)ModElf_Update,
    [ENTITY_DIE] = (void*)ModElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void ModElf_Init(ModElf* p) {
  if ((p->work[0] == MOD_ELF_ELPIZO) && !FLAG(gSystemSaveData.flags, MOD_ELPIZO_ELF)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if ((p->work[0] == MOD_ELF_PHANTOM) && !FLAG(gSystemSaveData.flags, MOD_PHANTOM_ELF)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(2));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  INIT_BODY(p, &sModElfHitboxDef, 8, NULL);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  p->floatCenter.x = p->pos.x;
  p->floatCenter.y = p->pos.y - PIXEL(48);
  p->work[2] = 0;
  ModElf_Update(p);
}

// 上下にふわふわ浮きながら, 話しかけられたらセリフを出す
static void ModElf_Update(ModElf* p) {
  UpdateSpriteAnimation(p);
  UNK_COORD(p)->x = p->floatCenter.x;
  UNK_COORD(p)->y = p->floatCenter.y + SIN(p->work[2]) * 12;
  p->spr.c = UNK_COORD(p);
  p->work[2]++;
  if ((p->work[2] & 31) == 0) {
    CreateElfParticle(UNK_COORD(p), 2);
  }
  switch (p->mode[1]) {
    case 0: {
      if (((p->body).status & BODY_STATUS_CHAT) && gInChat && (gHitboxManager.talkTo == &p->body)) {
        if (p->work[0] == MOD_ELF_ELPIZO) {
          MsgWin_ShowMessage(MSG_NPC(213));  // ……？
        } else {
          MsgWin_ShowMessage(MSG_NPC(212));  // ……？
        }
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      if (IS_MSG_OPEN()) {
        return;
      }
      gInChat = FALSE;
      p->mode[1] = 0;
      break;
    }
  }
}

static void ModElf_Die(ModElf* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static const HitboxDef sModElfHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  role : ROLE_CHAT,
  damage : 255,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(36), PIXEL(1)},
};
