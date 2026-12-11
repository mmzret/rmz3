#include "boss/phantom.h"
#include "boss_id.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "sprite.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/broken_part.h"
#include "world.h"

// ファントムが出すサブエンティティ, work[0] が 0 – 8 なら偽物の分身, 9 – 11 なら倒された偽物 (PHANTOM_SUB_DECOY_*), 12 ならまきびし
typedef struct PhantomSub {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  s32 hitDx;      // 0xB4, 当たった相手 (ふだんはプレイヤー, まきびしではそれを弾いたファントム) の x との差, 斬られた向きと弾かれる向きに使う
  u8 unk_b8[12];  // 0xB8
} PhantomSub;
static_assert(sizeof(PhantomSub) == sizeof(Enemy));

// PhantomSub.work[0], 種類, 0 – 8 は偽物の分身 (値は位置の番号)
#define PHANTOM_SUB_DECOY_BURST 9           // 倒された偽物, 崩れたあと破片と煙を散らす
#define PHANTOM_SUB_DECOY_CRUMBLE 10        // 倒された偽物, 崩れてパンテオン・ハンターの破片を出す
#define PHANTOM_SUB_DECOY_CRUMBLE_QUICK 11  // 倒された偽物, アニメの終わりを待たずに破片を出す
#define PHANTOM_SUB_MAKIBISHI 12            // まきびし

typedef void (*PhantomSubFunc)(PhantomSub*);

void CreatePhantomBlast(s32 x, s32 y, s32 speed, u8 angle);
void CreatePHunterDebris(Coords32* c, u8 kind, bool8 xflip, bool8 isRight);

static void PhantomSub_Init(PhantomSub* p);
void PhantomSub_Update(PhantomSub* p);
void PhantomSub_Die(PhantomSub* p);

const EnemyRoutine gPhantomSubRoutine = {
    [ENTITY_INIT] = (void*)PhantomSub_Init,
    [ENTITY_UPDATE] = (void*)PhantomSub_Update,
    [ENTITY_DIE] = (void*)PhantomSub_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 偽物の周りのどこかに爆発を 1 つ出し, 上半分のどれかの向きへ散らす
void PhantomSub_ScatterBlast(PhantomSub* p) {
  s32 x, y, speed;
  u8 angle;
  // IDIOM(plus-minus-n)
  x = p->pos.x + PIXEL((RANDOM(gRng) & 0x1F) - 16);
  y = p->pos.y - PIXEL(-RANDOM(gRng) % 48);
  speed = PIXEL(1);
  angle = 0x80 | (RANDOM(gRng) & 0x7F);
  CreatePhantomBlast(x, y, speed, angle);
}

void CreatePhantomDecoy(Entity* e, u8 idx) {
  PhantomSub* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PHANTOM_SUB);
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    if (idx < 4) {
      s32 x = (idx - 2) * PIXEL(48) + PIXEL(24);
      UNK_COORD(p)->x = e->pos.x + x;
    }
    if (idx > 4) {
      s32 x = (idx - 7) * PIXEL(48) + PIXEL(24);
      p->pos.x = e->pos.x + x;
    }
    p->owner = e;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    (p->spr).sprites = (*(void**)&e->kind);
    {
      u8 palID = *((u8*)e + 0x15);
      (p->spr).oam.paletteNum = palID >> 4;
    }
    p->work[0] = idx;
  }
}

// 倒された偽物の分身が崩れる姿を作る, kind (PHANTOM_SUB_DECOY_*) で崩れ方が変わる
void CreatePhantomDecoyDeath(PhantomSub* q, u8 kind) {
  PhantomSub* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PHANTOM_SUB);
    p->pos.x = q->pos.x;
    p->pos.y = q->pos.y;
    p->work[0] = kind;
    p->work[3] = q->hitDx > 0;
  }
}

// ファントムのまきびしを作る, kind は飛ぶ向き
void CreatePhantomMakibishi(Entity* q, u8 kind) {
  PhantomSub* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PHANTOM_SUB);
    p->pos.x = q->pos.x;
    p->pos.y = q->pos.y - PIXEL(10);
    p->work[0] = PHANTOM_SUB_MAKIBISHI;
    p->work[2] = kind;
    p->owner = q;
  }
}

static const HitboxDef sPhantomSubHitboxDefs[];
static const u8 sPhantomSubStartModes[];
void PhantomSub_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void PhantomSub_Init(PhantomSub* p) {
  if (p->work[0] == PHANTOM_SUB_MAKIBISHI) {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->flags |= FLIPABLE;
    p->flags |= DISPLAY;
    INIT_BODY(p, sPhantomSubHitboxDefs, 6, PhantomSub_OnHit);
    p->mode[1] = sPhantomSubStartModes[p->work[0]];
    PhantomSub_Update(p);
    return;
  }
  if (p->work[0] >= PHANTOM_SUB_DECOY_BURST) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->flags |= FLIPABLE;
    p->flags |= DISPLAY;
    p->mode[1] = sPhantomSubStartModes[p->work[0]];
    PhantomSub_Die(p);
    return;
  }

  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  INIT_BODY(p, sPhantomSubHitboxDefs, 1, PhantomSub_OnHit);
  p->mode[1] = sPhantomSubStartModes[p->work[0]];
  PhantomSub_Update(p);
}

static const BrokenPartDef sPhantomSubBrokenParts[4] = {
    {
     m : MOTION(OM019_PANTHEON_HUNTER, 6),
     lifetime : 255,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(0.5), PIXEL(-5)},
     velocityRandMask : {0xFF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
    {
     m : MOTION(OM019_PANTHEON_HUNTER,                                7),
     lifetime : 254,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(0.5), PIXEL(-2)},
     velocityRandMask : {0x7F, 0x7F},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
    {
     m : MOTION(OM019_PANTHEON_HUNTER,  8),
     lifetime : 254,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(-3)},
     velocityRandMask : {0x1FF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
    {
     m : MOTION(OM019_PANTHEON_HUNTER, 4),
     lifetime : 16,
     flags : BROKEN_PART_DIE_EXPLOSION,
     offset : {PIXEL(8), PIXEL(-24)},
     velocity : {PIXEL(-0.5), PIXEL(-1)},
     velocityRandMask : {0, 0},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
};  // 0x083697F4

static const HitboxDef sPhantomSubHitboxDefs[14] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 5,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(2), PIXEL(22), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 3,
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 2,
     range : {PIXEL(1), -PIXEL(2), PIXEL(22), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : 8,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(1), -PIXEL(8), PIXEL(8), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : 8,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(1), -PIXEL(2), PIXEL(22), PIXEL(8)},
     },
};  // 0x08369864

void nop_08091810(PhantomSub* p);

static const PhantomSubFunc sPhantomSubUpdates1[10] = {
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
    nop_08091810,
};

void PhantomSub_DecoyWait(PhantomSub* p);
void PhantomSub_DecoySlide(PhantomSub* p);
void PhantomSub_DecoyFadeOut(PhantomSub* p);
void PhantomSub_AfterimageFollow(PhantomSub* p);
void PhantomSub_AfterimageSpinOut(PhantomSub* p);
void PhantomSub_DecoySpinIn(PhantomSub* p);
void PhantomSub_MakibishiFly(PhantomSub* p);
void PhantomSub_MakibishiBounce(PhantomSub* p);
void PhantomSub_MakibishiStick(PhantomSub* p);
void PhantomSub_MakibishiKnockedAway(PhantomSub* p);

static const PhantomSubFunc sPhantomSubUpdates2[10] = {
    PhantomSub_DecoyWait,
    PhantomSub_DecoySlide,
    PhantomSub_DecoyFadeOut,
    PhantomSub_AfterimageFollow,
    PhantomSub_AfterimageSpinOut,
    PhantomSub_DecoySpinIn,
    PhantomSub_MakibishiFly,
    PhantomSub_MakibishiBounce,
    PhantomSub_MakibishiStick,
    PhantomSub_MakibishiKnockedAway,
};

void PhantomSub_DecoyBurst(PhantomSub* p);
void PhantomSub_DecoyCrumble(PhantomSub* p);
static void PhantomSub_DecoyCrumbleQuick(PhantomSub* p);
static void PhantomSub_MakibishiBreak(PhantomSub* p);

static const PhantomSubFunc sPhantomSubDeads[4] = {
    PhantomSub_DecoyBurst,
    PhantomSub_DecoyCrumble,
    PhantomSub_DecoyCrumbleQuick,
    PhantomSub_MakibishiBreak,
};

// ファントムが倒れたら消え, 斬られたら壊れ方に応じた破片を出して消える, 分身はファントムと同じ絵を写す
void PhantomSub_Update(PhantomSub* p) {
  BossPhantom* boss = (BossPhantom*)p->owner;
  Sprite* spr = &p->spr;
  if (p->work[0] == PHANTOM_SUB_MAKIBISHI) {
    if ((p->body).status & BODY_STATUS_DEAD) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 3;
      PhantomSub_Die(p);
      return;
    }
  } else {
    if (boss->mode[0] > ENTITY_UPDATE) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if ((p->body).status & BODY_STATUS_DEAD) {
      Coords32 c;
      PhantomSub_ScatterBlast(p);
      boss->partFlags |= (1 << 4);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(20);
      if ((p->body).status & BODY_STATUS_SLASHED) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), p->hitDx > 0);
        if ((p->body).status & BODY_STATUS_HIT_BY_ENCHANTABLE) {
          CreatePhantomDecoyDeath(p, PHANTOM_SUB_DECOY_CRUMBLE_QUICK);
        } else if (p->pos.y == Collision_FindFloorY(p->pos.x, p->pos.y)) {
          CreatePhantomDecoyDeath(p, PHANTOM_SUB_DECOY_CRUMBLE);
        } else {
          CreatePhantomDecoyDeath(p, PHANTOM_SUB_DECOY_BURST);
        }
      } else {
        CreatePhantomDecoyDeath(p, PHANTOM_SUB_DECOY_BURST);
      }
      EXIT_BODY(p);
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }
  (sPhantomSubUpdates1[p->mode[1]])(p);
  (sPhantomSubUpdates2[p->mode[1]])(p);
  if (p->work[0] != PHANTOM_SUB_MAKIBISHI) {
    Sprite* bossSpr;
    spr->spriteIdx = (boss->motion).table[(boss->motion).id][(boss->motion).cmdIdx].param;
    bossSpr = &boss->spr;
    spr->sprites = bossSpr->sprites;
    (spr->oam).tileNum = (bossSpr->oam).tileNum;
    p->savedPalID = boss->savedPalID;
  }
}

// モードに応じた倒れ方を呼ぶ
void PhantomSub_Die(PhantomSub* p) { (sPhantomSubDeads[p->mode[1]])(p); }

// 当たった相手との x の差を覚え, まきびし (work[0] == 12) は待っている間にファントムの攻撃を受けたら Mode9 で飛ばされる
void PhantomSub_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Entity* opp = (body->opponent)->owner;
  PhantomSub* p = (PhantomSub*)body->owner;
  if (p->work[0] == PHANTOM_SUB_MAKIBISHI) {
    if ((body->hitStatus & BODY_STATUS_HIT_NO_DAMAGE) && opp->kind == ENTITY_BOSS && opp->mode[1] == 1 && (opp->mode[2] == 1 || opp->mode[2] == 2) && opp->id == BOSS_PHANTOM && p->mode[1] == 8 && p->mode[2] == 3) {
      p->hitDx = opp->pos.x - p->pos.x;
      p->mode[1] = 9, p->mode[2] = 0;
    }
  } else {
    p->hitDx = pZero2->pos.x - p->pos.x;
  }
}

void nop_08091810(PhantomSub* _) {}

// ファントムの分身, ファントムと同じ絵で点滅し, ファントムのビットで当たり判定を付けたり消えたり Mode3 / Mode4 に移ったりする
void PhantomSub_DecoyWait(PhantomSub* p) {
  BossPhantom* boss = (BossPhantom*)p->owner;
  Sprite* spr = &p->spr;
  Sprite* bossSpr = &boss->spr;
  switch (p->mode[2]) {
    case 0: {
      Sprite_InitRegular(spr, bossSpr->sprites, &p->pos);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (boss->partFlags & (1 << 3)) Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[0]);
      if (p->work[2] == 0) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (++p->work[2] == 3) p->work[2] = 0;
      if (boss->partFlags & (1 << 0)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      if (boss->partFlags & (1 << 1)) p->mode[1] = 3, p->mode[2] = 0;
      if (boss->partFlags & (1 << 2)) p->mode[1] = 4, p->mode[2] = 0;
      break;
    }
  }
}

// 点滅しながら unk_coord.x まで横に滑り, 着いたら Mode0 に戻る
void PhantomSub_DecoySlide(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      bool32 isRight = UNK_COORD(p)->x - p->pos.x > 0;
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[2]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = isRight * PIXEL(2) - PIXEL(1);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (++p->work[2] == 4) p->work[2] = 0;
      p->pos.x += VELOCITY(p)->x;
      if (((UNK_COORD(p)->x - p->pos.x < 0) ? p->pos.x - UNK_COORD(p)->x : UNK_COORD(p)->x - p->pos.x) < 256) {
        p->pos.x = UNK_COORD(p)->x;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// しばらく置いたあと点滅しながら消える
void PhantomSub_DecoyFadeOut(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[2]);
      p->work[2] = 27;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if (p->work[2] % 3 == 2) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags |= DISPLAY;
      }
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->work[2]--;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      p->work[2]--;
      if (p->work[2] % 3 == 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ファントムの残像, ファントムと同じ絵で点滅しながら高さを合わせ, ファントムの bit0 で消える
void PhantomSub_AfterimageFollow(PhantomSub* p) {
  BossPhantom* boss = (BossPhantom*)p->owner;
  Sprite* spr = &p->spr;
  Sprite* bossSpr = &boss->spr;
  switch (p->mode[2]) {
    case 0: {
      Sprite_InitRegular(spr, bossSpr->sprites, &p->pos);
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (++p->work[2] == 4) p->work[2] = 0;
      p->pos.y = boss->pos.y;
      if (boss->partFlags & (1 << 0)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ファントムの残像, 回転する絵で点滅の間隔を広げながら消えていき, ファントムの bit0 で消える
void PhantomSub_AfterimageSpinOut(PhantomSub* p) {
  BossPhantom* boss = (BossPhantom*)p->owner;
  Sprite* spr = &p->spr;
  Sprite* bossSpr = &boss->spr;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[2]);
      Sprite_InitScaleRotateDouble(spr, bossSpr->sprites, &p->pos);
      p->flags |= AFFINE;
      p->flags2 |= (1 << 0);
      p->angle = 0;
      p->work[2] = 0;
      p->work[3] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 && p->work[3] < 86) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (++p->work[2] == p->work[3] >> 4) {
        p->work[3] += 3;
        p->work[2] = 0;
      }
      (p->spr).mag.y = (boss->spr).mag.y;
      if (boss->partFlags & (1 << 0)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ファントムの残像, ファントムと同じ回転する絵で点滅の間隔を詰めていき, ファントムの bit3 で Mode0 に戻る
void PhantomSub_DecoySpinIn(PhantomSub* p) {
  BossPhantom* boss = (BossPhantom*)p->owner;
  Sprite* spr = &p->spr;
  Sprite* bossSpr = &boss->spr;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[2]);
      Sprite_InitScaleRotateDouble(spr, bossSpr->sprites, &p->pos);
      p->flags |= AFFINE;
      p->flags2 |= (1 << 0);
      p->angle = 0;
      p->work[2] = 0;
      p->work[3] = 89;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (++p->work[2] == p->work[3] >> 4) {
        p->work[2] = 0;
        p->work[3] -= 3;
      }
      (p->spr).mag.y = (boss->spr).mag.y;
      if (boss->partFlags & (1 << 3)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// まきびしが work[2] で決まる向きへ飛び, 床に落ちたら Mode7 で止まる
void PhantomSub_MakibishiFly(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 angle;
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[6]);
      EnableSpriteAnimation_Normal(p);
      angle = p->work[2] * 2 + 62;
      VELOCITY(p)->x = COS(angle) << 2;
      VELOCITY(p)->y = SIN(angle) << 2;
      SetSpriteAnimation(p, MOTION(OM136_MAKIBISHI, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        p->pos.y += dy;
        p->mode[1] = 7, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// まきびしが work[2] で決まる向きへ跳ね上がり, 落ち始めたら Mode8 に移る
void PhantomSub_MakibishiBounce(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PHANTOM_SE);
      Hitbox_SetDefs(&p->body, &sPhantomSubHitboxDefs[8]);
      VELOCITY(p)->x = p->work[2] * PIXEL(1.5) - PIXEL(1.5);
      VELOCITY(p)->y = -PIXEL(4);
      SET_FACING(p, p->work[2] >> 1);
      SetSpriteAnimation(p, MOTION(OM136_MAKIBISHI, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > 0) p->mode[1] = 8, p->mode[2] = 0;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// まきびしが落ちて床に刺さり, しばらくするかファントムが倒れたら消える
void PhantomSub_MakibishiStick(PhantomSub* p) {
  Entity* boss = p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM136_MAKIBISHI, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        PlaySound(SE_PHANTOM_SE);
        p->pos.y += dy;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[3] = 192;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[3] == 0 || boss->mode[0] > ENTITY_UPDATE) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 3;
      }
      break;
    }
  }
}

// ファントムに弾かれたまきびしが飛んでいき, 画面から離れたら消える
void PhantomSub_MakibishiKnockedAway(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PHANTOM_SE);
      {
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = -PIXEL(3);
        VELOCITY(p)->x += (p->hitDx < 0) ? PIXEL(3) * 2 : 0;
      }
      VELOCITY(p)->y = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 斬られた分身が崩れたあと, 3 つの破片と煙を散らして消える
void PhantomSub_DecoyBurst(PhantomSub* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SET_FACING(p, p->work[3]);
      SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if ((p->work[2] & 3) == 0) PhantomSub_ScatterBlast(p);
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0) PlaySound(SE_ENEMY_EXPLODE);
      p->work[2]++;
      if (IsSpriteAnimEnd(p)) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(24);
        CreateBrokenPart(&c, &sPhantomSubBrokenParts[0], 0, p->work[3] | ((p->flags & X_FLIP) ? X_FLIP : 0));
        CreateBrokenPart(&c, &sPhantomSubBrokenParts[1], 0, p->work[3] | ((p->flags & X_FLIP) ? X_FLIP : 0));
        CreateBrokenPart(&c, &sPhantomSubBrokenParts[2], 0, p->work[3] | ((p->flags & X_FLIP) ? X_FLIP : 0));
        c.y = p->pos.y - PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
        c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x1F);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
        c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x1F);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

// 分身のハズレ枠が煙を出しながら崩れて消える
void PhantomSub_DecoyCrumble(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SET_FACING(p, p->work[3]);
      SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if ((p->work[2] & 3) == 0) PhantomSub_ScatterBlast(p);
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0) PlaySound(SE_ENEMY_EXPLODE);
      p->work[2]++;
      if (IsSpriteAnimEnd(p)) {
        CreatePHunterDebris(&p->pos, 0, (p->flags & X_FLIP) != 0, p->work[3]);
        CreateBrokenPart(&p->pos, &sPhantomSubBrokenParts[3], 0, p->work[3] | ((p->flags & X_FLIP) ? X_FLIP : 0));
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

// 分身のハズレ枠が崩れたあと, アニメの終わりを待たずに破片を出して消える
static void PhantomSub_DecoyCrumbleQuick(PhantomSub* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SET_FACING(p, p->work[3]);
      SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if ((p->work[2] & 3) == 0) PhantomSub_ScatterBlast(p);
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0) PlaySound(SE_ENEMY_EXPLODE);
      p->work[2]++;
      CreatePHunterDebris(&p->pos, 0, (p->flags & X_FLIP) != 0, p->work[3]);
      CreateBrokenPart(&p->pos, &sPhantomSubBrokenParts[3], 0, p->work[3] | ((p->flags & X_FLIP) ? X_FLIP : 0));
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

static void PhantomSub_MakibishiBreak(PhantomSub* p) {
  Coords32 c;
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(8);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static const u8 sPhantomSubStartModes[16] = {1, 1, 1, 1, 2, 5, 5, 5, 5, 0, 1, 2, 6, 0, 0, 0};  // 0x08369A14
