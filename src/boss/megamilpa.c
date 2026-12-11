#include "boss/megamilpa.h"

#include "boss.h"
#include "camera.h"
#include "enemy/megamilpa_node.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "mod.h"
#include "projectile.h"
#include "quake.h"
#include "random.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef void (*MegamilpaFunc)(Megamilpa*);

void CreateMegamilpaGravel(Coords32* c, Coords32* d);
void CreateMegamilpaShards(Entity*, Coords32*);

static const s32 sMegamilpaHoleXs[2];
static const u8 sMegamilpaAttackModes[2];
extern const HitboxDef gMegamilpaCoreHitboxes[3][3];
extern const MotionID gMegamilpaMotions[5];
extern const u8 gMegamilpaCoreHitboxIdx[5];
static const HitboxDef gMegamilpaCoreHitbox;
static const u8 sMegamilpa_InitModes[4];

static void Megamilpa_Init(Megamilpa* p);
static void Megamilpa_Update(Megamilpa* p);
static void Megamilpa_Die(Megamilpa* p);

const BossRoutine gMegamilpaRoutine = {
    [ENTITY_INIT] = (void*)Megamilpa_Init,
    [ENTITY_UPDATE] = (void*)Megamilpa_Update,
    [ENTITY_DIE] = (void*)Megamilpa_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Megamilpa_Init(Megamilpa* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMegamilpa_InitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  // FAKEMATCH(staged-store)
  (p->home).x = p->pos.x >> 8;
  (p->home).x = (((p->home).x / 240) * PIXEL(240)) + PIXEL(120);
  (p->home).y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(4);
  p->pos.x = (p->home).x;
  p->pos.y = (p->home).y;
  p->nodeSignals = 0;
  p->prevMode = 0xFF, p->repeatCount = 0;
  if (p->work[0] == 0) {
    s32 i;
    for (i = 0; i < 11; i++) {
      if (i != 5) {
        MegamilpaNode* node = CreateMegamilpaNode(i);
        node->parent = p;
      }
    }
    if (FLAG(gSystemSaveData.flags, MOD_MEGAMILPA)) {
      ResetBossBody((void*)p, &gMegamilpaCoreHitbox, 80);
    } else {
      ResetBossBody((void*)p, &gMegamilpaCoreHitbox, 64);
    }
    LOAD_OBJECT_GRAPHIC(OM005_GRAVEL);
  }
  Megamilpa_Update(p);
}

static void nop_0803d6a0(Megamilpa* _);

void Megamilpa_WaitForScript(Megamilpa* p);
void Megamilpa_ChooseNextMode(Megamilpa* p);
void Megamilpa_ArcAttackStart(Megamilpa* p);
static void Megamilpa_ArcAttack(Megamilpa* p);
static void Megamilpa_RiseAttackStart(Megamilpa* p);
static void Megamilpa_RiseAttack(Megamilpa* p);

static void Megamilpa_Update(Megamilpa* p) {
  static const MegamilpaFunc sMegamilpaUpdates1[6] = {
      nop_0803d6a0,
      nop_0803d6a0,
      nop_0803d6a0,
      nop_0803d6a0,
      nop_0803d6a0,
      nop_0803d6a0,
  };
  static const MegamilpaFunc sMegamilpaUpdates2[6] = {
      Megamilpa_WaitForScript,
      Megamilpa_ChooseNextMode,
      Megamilpa_ArcAttackStart,
      Megamilpa_ArcAttack,
      Megamilpa_RiseAttackStart,
      Megamilpa_RiseAttack,
  };

  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    Megamilpa_Die(p);
    return;
  }

  (sMegamilpaUpdates1[p->mode[1]])(p);
  (sMegamilpaUpdates2[p->mode[1]])(p);
}

// 倒されたときの演出, 地上に出ていれば落ちて地面で爆発し, しばらくしてアイテムを落とす
static void Megamilpa_Die(Megamilpa* p) {
  switch (p->mode[1]) {
    case 0: {
      StopSound(SE_UNK_10d);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      EXIT_BODY(p);
      if (!(p->flags & DISPLAY)) {
        p->mode[1] += 2;
        break;
      }
      VELOCITY(p)->y = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        PlaySound(SE_ENEMY_EXPLODE);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        CreateMegamilpaShards((Entity*)p, &p->pos);
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      p->work[2] = 120;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        gStageRun.vm.active |= VM_FLAG1;
        TryDropItem(9, &p->pos);
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

// 穴から砂利と土煙を飛ばす, hole が 0 なら出てくる穴, 1 なら反対の穴
static void Megamilpa_KickUpDirt(Megamilpa* p, u8 hole, u8 attack) {
  Coords32 d, c;
  if (hole) {
    // FAKEMATCH(plus-minus-n)
    d.x = -PIXEL(2.5);
    d.x += RANDOM(gRng) % PIXEL(5);
    // FAKEMATCH(staged-store)
    d.y = -PIXEL(1);
    d.y -= RANDOM(gRng) & 0x1FF;
  } else {
    // IDIOM(plus-minus-n)
    d.x = (RANDOM(gRng) & 0x3FF) - PIXEL(2);
    // FAKEMATCH(staged-store)
    d.y = -PIXEL(1);
    d.y -= RANDOM(gRng) & 0x1FF;
  }

  c.x = (p->home).x;
  if (hole != p->unk_be[0]) {
    c.x -= sMegamilpaHoleXs[attack];
  } else {
    c.x += sMegamilpaHoleXs[attack];
  }
  c.x -= PIXEL(16);
  c.x += RANDOM(gRng) & 0x1FFF;
  c.y = (p->home).y;
  CreateMegamilpaGravel(&c, &d);

  c.x = (p->home).x;
  if (hole != p->unk_be[0]) {
    c.x -= sMegamilpaHoleXs[attack];
  } else {
    c.x += sMegamilpaHoleXs[attack];
  }
  c.x -= PIXEL(16);
  c.x += RANDOM(gRng) & 0x1FFF;
  c.y = (p->home).y + PIXEL(6);
  CreateBattleVFX(BATTLE_VFX_PUFF, &c);
}

// 縦の攻撃で節が穴を出入りしている間, 地鳴りを鳴らして穴から土煙を上げ, 地面を揺らす
static void Megamilpa_RiseRumble(Megamilpa* p) {
  bool8 cond1 = (p->progress < 120);
  bool8 cond2 = (p->progress > 196);

  if (cond1 || cond2) {
    if (!p->rumbling) {
      PlaySound(SE_UNK_10d);
      p->rumbling = TRUE;
    }
  } else {
    if (p->rumbling) {
      StopSound(SE_UNK_10d);
      p->rumbling = FALSE;
    }
  }

  p->progress++;
  if ((p->progress & 3) == 0) {
    if (cond1) {
      Megamilpa_KickUpDirt(p, 0, 1);
      AppendQuake(3, &p->pos);
    }
    if (cond2) {
      Megamilpa_KickUpDirt(p, 1, 1);
      AppendQuake(3, &p->pos);
    }
  }
}

static void nop_0803d6a0(Megamilpa* _) {}

void Megamilpa_WaitForScript(Megamilpa* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[2]++;
      break;
    }
    case 2: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

void Megamilpa_ChooseNextMode(Megamilpa* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      Hitbox_SetDefs(&p->body, &gMegamilpaCoreHitbox);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) {
        u8 val;
        do {
          val = sMegamilpaAttackModes[RANDOM(gRng) & 1];
          if (val == p->prevMode) {
            p->repeatCount++;
          } else {
            p->repeatCount = 0;
          }
        } while (p->repeatCount > 1);
        p->prevMode = val;
        p->mode[1] = val, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 半円を描く攻撃の前に, 地面を掘って揺らし, 終わったら節に合図する
void Megamilpa_ArcAttackStart(Megamilpa* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_10d);
      p->work[2] = 32;
      p->unk_be[0] = RANDOM(gRng) & 1;
      p->unk_be[1] = RANDOM(gRng) & 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] & 3) == 0) Megamilpa_KickUpDirt(p, 0, 0);
      if (p->work[2] > 0) {
        p->work[2]--;
      } else {
        p->nodeSignals |= 1;
        p->mode[1] = 3, p->mode[2] = 0;
      }
      AppendQuake(3, &p->pos);
      break;
    }
  }
}

// 半円の攻撃, 本体 (弱点の節) が穴から出て半円を描いて反対の穴へ潜り, 真上でレモン弾を撃つ
static void Megamilpa_ArcAttack(Megamilpa* p) {
  switch (p->mode[2]) {
    case 0: {
      p->nodeSignals &= ~1;
      p->work[2] = 85;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] & 3) == 0) Megamilpa_KickUpDirt(p, 0, 0);
      AppendQuake(3, &p->pos);
      if (p->work[2] > 0) {
        p->work[2]--;
      } else {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->flags |= DISPLAY;
      p->work[2] = 0;
      p->work[3] = 0;
      p->progress = p->unk_be[0] * Q8(128);
      SET_FACING_2(p, p->unk_be[1]);
      SET_YFLIP_2(p, p->unk_be[1]);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = 192;
      VELOCITY(p)->x *= 1 - p->unk_be[0] * 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 n;
      p->pos.x = COS(p->progress >> 8) * 72;
      p->pos.x += (p->home).x;
      p->pos.y = -SIN(p->progress >> 8) * 72;
      p->pos.y += (p->home).y;
      if (p->work[2] == 0) {
        u8 be0 = p->unk_be[0];
        if ((p->progress > Q8(64) ? be0 != 1 : be0 != 0) || p->progress == Q8(64)) {
          Coords32 c;
          s32 angle;
          p->work[2] = 1;
          n = p->progress >> 8;
          n = 128 - n;
          n *= 5;
          n /= 128;
          n *= 32;
          angle = 128 - n;
          if (p->unk_be[1]) angle += 128;
          // FAKEMATCH(staged-store)
          c.x = p->pos.x;
          c.x += COS(angle) * 12;
          c.y = p->pos.y;
          c.y += -SIN(angle) * 12;
          PlaySound(SE_ENEMY_SHOT);
          CreateLemon(&c, p->unk_be[1] ? PIXEL(2) : -PIXEL(2), n - 128);
        }
      }
      p->progress += VELOCITY(p)->x;
      n = 127 - p->unk_be[0] * 126;
      n <<= 8;
      if ((p->progress > n ? p->unk_be[0] != 1 : p->unk_be[0] != 0) || p->progress == n) {
        p->progress = n;
        p->mode[2]++;
      }
      n = p->progress >> 8;
      n *= 5;
      n /= 128;
      if (n > 4) n = 4;
      SetSpriteAnimation(p, gMegamilpaMotions[n]);
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &gMegamilpaCoreHitboxes[0][gMegamilpaCoreHitboxIdx[n]]);
      p->work[3]++;
      if ((p->work[3] & 3) == 0) Megamilpa_KickUpDirt(p, p->work[2], 0);
      AppendQuake(3, &p->pos);
      break;
    }
    case 4: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &gMegamilpaCoreHitbox);
      p->progress = 85;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->work[3]++;
      if ((p->work[3] & 3) == 0) Megamilpa_KickUpDirt(p, 1, 0);
      AppendQuake(3, &p->pos);
      if (--p->progress == 0) {
        StopSound(SE_UNK_10d);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 縦に昇り降りする攻撃の前に, 地面を掘って揺らし, 終わったら節に合図する
static void Megamilpa_RiseAttackStart(Megamilpa* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_10d);
      p->work[2] = 32;
      p->unk_be[0] = RANDOM(gRng) & 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] & 3) == 0) Megamilpa_KickUpDirt(p, 0, 1);
      AppendQuake(3, &p->pos);
      if (p->work[2] > 0) {
        p->work[2]--;
      } else {
        p->nodeSignals |= 2;
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 縦の攻撃, 本体 (弱点の節) が穴の脇を昇り, 反対の穴を降りてから潜る
static void Megamilpa_RiseAttack(Megamilpa* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM160_MEGAMILPA, 12));
      UpdateSpriteAnimation(p);
      p->nodeSignals &= ~2;
      p->work[2] = 120;
      p->rumbling = FALSE;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] & 3) == 0) Megamilpa_KickUpDirt(p, 0, 1);
      if (p->work[2] > 0) {
        p->work[2]--;
      } else {
        p->progress = 0;
        p->work[3] = 0;
        p->mode[2]++;
      }
      AppendQuake(3, &p->pos);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &gMegamilpaCoreHitboxes[0][0]);
      p->flags |= DISPLAY;
      SET_FACING_2(p, p->unk_be[0] ^ p->work[3]);
      // FAKEMATCH(plus-minus-n)
      p->pos.x = (p->home).x + PIXEL(48);
      p->pos.x -= (p->unk_be[0] ^ p->work[3]) * PIXEL(96);
      p->pos.y = (p->home).y;
      p->pos.y -= p->work[3] * PIXEL(160);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->y = p->work[3] * PIXEL(2) - PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3]) {
        if (p->pos.y > (p->home).y) p->mode[2]++;
      } else {
        if (p->pos.y < (p->home).y - PIXEL(160)) p->mode[2]++;
      }
      Megamilpa_RiseRumble(p);
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &gMegamilpaCoreHitbox);
      if (p->work[3]) {
        p->mode[2] += 2;
        break;
      }
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        p->work[3]++;
        p->mode[2] = 2;
      }
      Megamilpa_RiseRumble(p);
      break;
    }
    case 6: {
      p->flags &= ~DISPLAY;
      p->progress = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->progress != 0) {
        p->progress--;
      } else {
        StopSound(SE_UNK_10d);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      if ((p->progress & 3) == 0) Megamilpa_KickUpDirt(p, 1, 1);
      AppendQuake(3, &p->pos);
      break;
    }
  }
}

const HitboxDef gMegamilpaCoreHitboxes[3][3] = {
    // 0
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          damage : 4,
          remaining : 2,
          layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
          range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
        },      {
          kind : HITBOX_HURT,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 5,
          remaining : 1,
          range : {PIXEL(248), PIXEL(0), PIXEL(11), PIXEL(20)},
        },       {
          kind : HITBOX_HURT,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 5,
          remaining : 0,
          layer : {noDamage : 0xFFFFFFFF},
          range : {PIXEL(4), PIXEL(0), PIXEL(15), PIXEL(20)},
        }, },

    // 1
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          damage : 4,
          remaining : 2,
          layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
          range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
        },        {
          kind : HITBOX_HURT,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 5,
          remaining : 1,
          range : {PIXEL(0), PIXEL(8), PIXEL(20), PIXEL(11)},
        },                  {
          kind : HITBOX_HURT,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 5,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0xFFFFFFFF},
          range : {PIXEL(0), PIXEL(252), PIXEL(20), PIXEL(15)},
        }, },

    // 2
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          damage : 4,
          remaining : 2,
          layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
          range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 5,
          remaining : 1,
          range : {PIXEL(8), PIXEL(0), PIXEL(11), PIXEL(20)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ENEMY,
          role : ROLE_BOSS,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 5,
          hardness : METAL,
          remaining : 0,
          layer : {noDamage : 0xFFFFFFFF},
          range : {PIXEL(252), PIXEL(0), PIXEL(15), PIXEL(20)},
        }, },
};

static const HitboxDef gMegamilpaCoreHitbox = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  role : ROLE_BOSS,
  attr : {hurtMask : 0xFFFFFFFF},
  hitzone : 0,
  remaining : 0,
  range : {PIXEL(4), PIXEL(0), PIXEL(8), PIXEL(16)},
};  // 0x08361AA0

static const u8 sMegamilpa_InitModes[4] = {0, 0, 0, 0};  // 0x08361AB8

// 本体と節が出入りする 2 つの穴の, home から見た x (半円の攻撃, 縦の攻撃)
static const s32 sMegamilpaHoleXs[2] = {PIXEL(72), PIXEL(48)};

// ChooseNextMode で選ぶ技 (半円の攻撃, 縦の攻撃)
static const u8 sMegamilpaAttackModes[2] = {2, 4};

const MotionID gMegamilpaMotions[5] = {
    MOTION(CM160_MEGAMILPA, 12),
    MOTION(CM160_MEGAMILPA, 13),
    MOTION(CM160_MEGAMILPA, 14),
    MOTION(CM160_MEGAMILPA, 15),
    MOTION(CM160_MEGAMILPA, 16),
};

// gMegamilpaMotions の向きごとの gMegamilpaCoreHitboxes の添字
const u8 gMegamilpaCoreHitboxIdx[5] = {0, 0, 3, 6, 6};
