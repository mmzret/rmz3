#include "boss/blizzack.h"

#include "boss.h"
#include "element.h"
#include "enemy/blizzack_sub.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "quake.h"
#include "random.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef void (*BlizzackFunc)(Blizzack*);

void CreateBlizzackBlizzard(Entity*);
void CreateBlizzackDoubleBlizzard(Entity*);
void CreateBlizzackParticle(Coords32*, u8, u8, s32, s32);
Entity* CreateBlizzackHornMissile(Entity*, u8, u8);
void CreateBlizzackIceBomb(Entity*, u8);

static const BlizzackFunc sBlizzackDeads[3];
static const HitboxDef sBlizzackHitboxDefs[4];
static const BlizzackFunc sBlizzackUpdates[21];
static const Coords32 sBlizzackElementCoord;

static void Blizzack_ClampX(Blizzack* p);

static void Blizzack_Init(Blizzack* p);
static void Blizzack_Update(Blizzack* p);
static void Blizzack_Die(Blizzack* p);

const BossRoutine gBlizzackRoutine = {
    [ENTITY_INIT] = (void*)Blizzack_Init,
    [ENTITY_UPDATE] = (void*)Blizzack_Update,
    [ENTITY_DIE] = (void*)Blizzack_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateBlizzack(Coords32* c) {
  Blizzack* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_BLIZZACK);
    p->pos = *c;
    p->work[0] = 0, p->work[1] = 0;
  }
}

static void Blizzack_Init(Blizzack* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  LOAD_OBJECT_GRAPHIC(OM100_BLIZZACK_HORNS);
  LOAD_OBJECT_GRAPHIC(OM098_BLIZZACK_ICE);
  LOAD_OBJECT_GRAPHIC(OM099_BLIZZACK_CHILL);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 0));
  SET_FACING_2(p, FALSE);
  p->maxHp = 64;
  ResetBossBody((void*)p, &sBlizzackHitboxDefs[0], 64);
  (p->spr).oam.priority = 2;
  p->ceilingY = Collision_FindCeilingY(p->pos.x, p->pos.y);
  p->leftWallX = Collision_FindLeftWallX(p->pos.x, p->ceilingY);
  p->rightWallX = Collision_FindRightWallX(p->pos.x, p->ceilingY);
  p->centerX = p->leftWallX + (p->rightWallX - p->leftWallX) / 2;
  p->pos.y = p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  p->lastX = p->pos.x;
  p->zeroFrozen = 0;
  p->iceSpikeCount = 0;
  p->unk_c7 = 0;
  p->se = -1;
  p->link = (Entity*)CreateBlizzackSub((Entity*)p, BLIZZACK_SUB_HORN, FALSE);
  p->link->mode[2] = 1;
  ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 0);
  p->lastModes[0] = 3;
  p->lastModes[1] = 3;
  p->lastModes[2] = 3;
  p->elfx = NULL;
  p->hornTimer = 0;
  p->mode[1] = 0, p->mode[2] = 1;
  Blizzack_Update(p);
}

// 攻撃を受けたら属性の演出を付け, 炎なら角を溶かし, リコイルロッドなら吹き飛ぶ
static void Blizzack_Update(Blizzack* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    Blizzack_Die(p);
    return;
  }
  Blizzack_ClampX(p);
  if ((p->body).status & BODY_STATUS_WHITE) {
    p->attackedFromRight = p->pos.x < pZero2->pos.x;
    if (p->elfx == NULL) {
      p->elfx = Element_ApplyEffect(26, (HitboxEntity*)p, &sBlizzackElementCoord);
    }
    if (Element_IsEffectDone(p->elfx)) {
      p->elfx = NULL;
    }
    if ((p->body).hitElement == ELEMENT_FLAME) {
      p->hornTimer = -128;
    }
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 19, p->mode[2] = 1;
    }
  }
  (sBlizzackUpdates[p->mode[1]])(p);
}

static void Blizzack_Die(Blizzack* p) { (sBlizzackDeads[p->mode[1]])(p); }

// スクリプトの合図があるまで立って待つ
static void Blizzack_Appear(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 0));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 0);
    p->mode[2] = 0;
    p->work[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
    p->mode[1] = 1, p->mode[2] = 1;
  }
}

// 合図を受けて吠え, イベントが終わったら戦闘を始める
static void Blizzack_Roar(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 1));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 1);
    p->mode[2] = 0;
    PlaySound(SE_BLIZZACK_VOICE);
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p) && !(gStageRun.vm.active & VM_ACTIVE)) {
    p->mode[1] = 2, p->mode[2] = 1;
  }
}

// ゼロとの距離と残り体力で次の技を乱数で選ぶ, 同じ技は続けて 2 回まで, ダブルブリザードは A ランク以上
static void Blizzack_ChooseNextMode(Blizzack* p) {
  s32 dist;
  s32 r;
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 0));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 0);
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, pZero2->pos.x > p->pos.x);
  dist = ((pZero2->pos.x - p->pos.x < 0) ? p->pos.x - pZero2->pos.x : pZero2->pos.x - p->pos.x);
  r = RANDOM(gRng) & 31;
  if (dist < PIXEL(56)) {
    if (r < 8) {
      p->mode[1] = 4, p->mode[3] = 13;
    } else if ((gScore.total)->rank > RANK_B) {
      if ((r >= 16) && (p->maxHp / 2 > (p->body).hp)) {
        p->mode[1] = 10;
      } else {
        p->mode[1] = 7;
      }
    } else {
      p->mode[1] = 7, p->mode[2] = 1;
    }
  } else if (dist < PIXEL(80)) {
    if (p->maxHp / 2 > (p->body).hp) {
      if (r < 8) {
        p->mode[1] = 4, p->mode[3] = 5;
      } else if (r < 20) {
        if (p->hornTimer == 0) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 4, p->mode[3] = 5;
        }
      } else {
        p->mode[1] = 4, p->mode[3] = 13;
      }
    } else if (p->maxHp / 4 * 3 > (p->body).hp) {
      if (r < 3) {
        p->mode[1] = 3;
      } else if (r < 8) {
        p->mode[1] = 4, p->mode[3] = 5;
      } else if (r < 20) {
        if (p->hornTimer == 0) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 4, p->mode[3] = 5;
        }
      } else {
        p->mode[1] = 4, p->mode[3] = 13;
      }
    } else {
      if (r < 6) {
        p->mode[1] = 3;
      } else if (r < 13) {
        p->mode[1] = 4, p->mode[3] = 5;
      } else if (r < 25) {
        if (p->hornTimer == 0) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 4, p->mode[3] = 5;
        }
      } else {
        p->mode[1] = 4, p->mode[3] = 13;
      }
    }
  } else {
    if (p->maxHp / 2 > (p->body).hp) {
      if (r < 6) {
        p->mode[1] = 4, p->mode[3] = 5;
      } else if (r < 14) {
        if (p->hornTimer == 0) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 4, p->mode[3] = 5;
        }
      } else if (r < 24) {
        p->mode[1] = 4, p->mode[3] = 13;
      } else if ((gScore.total)->rank > RANK_B) {
        p->mode[1] = 10;
      } else {
        p->mode[1] = 7;
      }
    } else if (p->maxHp / 4 * 3 > (p->body).hp) {
      if (r < 4) {
        p->mode[1] = 3;
      } else if (r < 14) {
        p->mode[1] = 4, p->mode[3] = 5;
      } else if (r < 18) {
        if (p->hornTimer == 0) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 4, p->mode[3] = 5;
        }
      } else {
        p->mode[1] = 4, p->mode[3] = 13;
      }
    } else {
      if (r < 6) {
        p->mode[1] = 3;
      } else if (r < 13) {
        p->mode[1] = 4, p->mode[3] = 5;
      } else if (r < 25) {
        if (p->hornTimer == 0) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 4, p->mode[3] = 5;
        }
      } else {
        p->mode[1] = 4, p->mode[3] = 13;
      }
    }
  }
  if (p->lastModes[0] == p->mode[1] && p->lastModes[0] == p->lastModes[1]) {
    p->mode[1] = 2;
  } else {
    p->lastModes[2] = p->lastModes[1];
    p->lastModes[1] = p->lastModes[0];
    p->lastModes[0] = p->mode[1];
  }
  p->mode[2] = 1;
}

// ゼロの方を向いて 32 フレーム待つ
static void Blizzack_Wait(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 0));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 0);
    p->mode[2] = 0;
    p->work[2] = 32;
  }
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, pZero2->pos.x > p->pos.x);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 2, p->mode[2] = 1;
  }
}

// 吠えながら身をかがめ, mode[3] の跳ぶ技へ進む
static void Blizzack_PrepareJump(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 2));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 2);
    p->mode[2] = 0;
    PlaySound(SE_BLIZZACK_VOICE);
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = p->mode[3], p->mode[2] = 1;
  }
}

// ゼロのいる位置へ跳んで踏みつけにいく
static void Blizzack_Jump(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 3));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 3);
    p->mode[2] = 0;
    VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 52;
    VELOCITY(p)->y = -PIXEL(39) / 4;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(3) / 8;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 6, p->mode[2] = 1;
  }
}

// 着地して部屋を揺らし, 左右に冷気の雲を出す
static void Blizzack_Stamp(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 4));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 4);
    p->mode[2] = 0;
    p->work[2] = 0;
    PlaySound(SE_UNK_91);
    AppendQuake(4, &p->pos);
  }
  UpdateSpriteAnimation(p);
  if ((p->work[2]++ & 7) == 0) {
    CreateBlizzackParticle(&p->pos, 0, 1, 280, -(p->work[2] * 4) - 64);
    CreateBlizzackParticle(&p->pos, 0, 1, -280, -(p->work[2] * 4) - 64);
  }
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 1;
  }
}

static void Blizzack_StartBlizzard(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 7));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 7);
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    Hitbox_SetDefs(&p->body, &sBlizzackHitboxDefs[2]);
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 8, p->mode[2] = 1;
  }
}

// ブリザードの風を 180 フレーム出す
static void Blizzack_Blizzard(Blizzack* p) {
  if (p->mode[2] != 0) {
    p->mode[2] = 0;
    p->work[2] = 180;
    CreateBlizzackBlizzard((Entity*)p);
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 9, p->mode[2] = 1;
  }
}

static void Blizzack_EndBlizzard(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 8));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 8);
    p->mode[2] = 0;
    p->work[2] = 8;
    Hitbox_SetDefs(&p->body, &sBlizzackHitboxDefs[0]);
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 3, p->mode[2] = 1;
  }
}

static void Blizzack_StartDoubleBlizzard(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 9));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 9);
    p->mode[2] = 0;
    Hitbox_SetDefs(&p->body, &sBlizzackHitboxDefs[2]);
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 11, p->mode[2] = 1;
  }
}

// ダブルブリザードの風と壁から伸びる氷柱を出し, 180 フレーム続ける
static void Blizzack_DoubleBlizzard(Blizzack* p) {
  if (p->mode[2] != 0) {
    p->mode[2] = 0;
    p->work[2] = 180;
    CreateBlizzackDoubleBlizzard((Entity*)p);
    CreateBlizzackSub((Entity*)p, BLIZZACK_SUB_ICICLE, (p->flags & X_FLIP) != 0);
    p->se = PlaySound(SE_BLIZZACK_BLIZARD);
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 12, p->mode[2] = 1;
  }
}

static void Blizzack_EndDoubleBlizzard(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 8));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 8);
    p->mode[2] = 0;
    p->work[2] = 8;
    StopSound(p->se);
    Hitbox_SetDefs(&p->body, &sBlizzackHitboxDefs[0]);
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 3, p->mode[2] = 1;
  }
}

// フローズンボムを投げに跳ぶ, ゼロが近ければ乱数でゼロへ向かうか離れる
static void Blizzack_BombJump(Blizzack* p) {
  if (p->mode[2] != 0) {
    s32 fromCenter, zx, dx;
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 3));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 3);
    p->mode[2] = 0;
    fromCenter = p->centerX - p->pos.x;
    if (fromCenter > PIXEL(120)) {
      VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 26;
      p->work[3] = 2;
    } else {
      zx = pZero2->pos.x;
      dx = zx - p->pos.x;
      if (dx > PIXEL(80)) {
        VELOCITY(p)->x = dx / 52;
        p->work[3] = 0;
      } else if (fromCenter > PIXEL(160)) {
        VELOCITY(p)->x = (p->pos.x - zx) / 26;
        p->work[3] = 1;
      } else if (RANDOM(gRng) & 1) {
        VELOCITY(p)->x = dx / 26;
        p->work[3] = 2;
      } else {
        VELOCITY(p)->x = (p->pos.x - zx) / 26;
        p->work[3] = 1;
      }
    }
    VELOCITY(p)->y = -PIXEL(39) / 4;
    p->work[2] = 16;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(3) / 8;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 14, p->mode[2] = 1;
  }
}

// 跳びながらゼロの方を向き, 14 フレーム目にフローズンボムを 2 つ投げる
// 132 対 139 命令, 残差は work[3] の分岐だけ (原典は両腕で dx と y と定数を読み, y + 定数 の加算で合流する)
// Tier A は試済 (腕ごとの式, 三項演算子, 変数 ofs, 局所 dx/y, 腕ごとのブロック局所 y), 未: Tier B-C
NON_MATCH static void Blizzack_Bomb(Blizzack* p) {
#ifdef NONMATCHING_C
  u8 angle;
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 15));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 14);
    p->mode[2] = 0;
    p->work[2] = 0;
  }
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, pZero2->pos.x > p->pos.x);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(3) / 8;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (++p->work[2] == 14) {
    if (p->work[3] == 1) {
      s32 y = p->pos.y - PIXEL(32);
      angle = (ArcTan2((pZero2->pos.x - p->pos.x) >> 4, (pZero2->pos.y - y) >> 4) + 0x4000) >> 8;
    } else {
      s32 y = p->pos.y + PIXEL(48);
      angle = (ArcTan2((pZero2->pos.x - p->pos.x) >> 4, (pZero2->pos.y - y) >> 4) + 0x4000) >> 8;
    }
    PlaySound(SE_BLIZZACK_BOMB);
    CreateBlizzackIceBomb((Entity*)p, angle + 6);
    CreateBlizzackIceBomb((Entity*)p, angle - 6);
  }
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 15, p->mode[2] = 1;
  }
#else
  INCFUNC("asm/func/Blizzack_Bomb.inc");
#endif
}

// フローズンボムを投げたあと落ちて, 着地したら次へ進む
static void Blizzack_BombFall(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 3));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 3);
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(3) / 8;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
    p->mode[1] = 16, p->mode[2] = 1;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
}

// フローズンボムのあと着地して部屋を揺らし, 48 フレーム後に次の技を選ぶ
static void Blizzack_BombStamp(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 4));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 4);
    p->mode[2] = 0;
    p->work[2] = 0;
    PlaySound(SE_UNK_91);
    AppendQuake(4, &p->pos);
  }
  UpdateSpriteAnimation(p);
  if ((p->work[2]++ & 15) == 0) {
    CreateBlizzackParticle(&p->pos, 0, 1, 280, -(p->work[2] * 4) - 64);
    CreateBlizzackParticle(&p->pos, 0, 1, -280, -(p->work[2] * 4) - 64);
  }
  if (p->work[2] == 48) {
    if (p->zeroFrozen != 0) {
      p->mode[1] = 4, p->mode[2] = 1;
      p->mode[3] = 5;
    } else if (p->iceSpikeCount >= 2) {
      if ((p->maxHp / 2 > (p->body).hp) && ((gScore.total)->rank > RANK_B)) {
        p->mode[1] = 10, p->mode[2] = 1;
      } else {
        p->mode[1] = 7, p->mode[2] = 1;
      }
    } else if ((RANDOM(gRng) & 7) == 0) {
      p->mode[1] = 2, p->mode[2] = 1;
    } else if (RANDOM(gRng) & 1) {
      p->mode[1] = 7, p->mode[2] = 1;
    } else {
      p->mode[1] = 4, p->mode[2] = 1;
      p->mode[3] = 13;
    }
  }
}

// 氷の角を 4 本飛ばす, ゼロが高い所にいれば上向きに撃つ
static void Blizzack_HornMissile(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 5));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 5);
    p->mode[2] = 0;
    p->work[2] = 24;
  }
  UpdateSpriteAnimation(p);
  if (p->work[2] == 12) {
    if (p->pos.y - PIXEL(64) > pZero2->pos.y) {
      CreateBlizzackHornMissile((Entity*)p, 1, 4);
      CreateBlizzackHornMissile((Entity*)p, 1, 5);
      CreateBlizzackHornMissile((Entity*)p, 1, 6);
      CreateBlizzackHornMissile((Entity*)p, 1, 7);
    } else {
      CreateBlizzackHornMissile((Entity*)p, 1, 0);
      CreateBlizzackHornMissile((Entity*)p, 1, 1);
      CreateBlizzackHornMissile((Entity*)p, 1, 2);
      CreateBlizzackHornMissile((Entity*)p, 1, 3);
    }
  }
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 18, p->mode[2] = 1;
  }
}

static void Blizzack_EndHornMissile(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 6));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 6);
    p->mode[2] = 0;
    p->work[2] = 8;
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 3, p->mode[2] = 1;
  }
}

// リコイルロッドで殴られた方と逆へ吹き飛び, 着地して属性エフェクトが消えたら起き上がる
static void Blizzack_KnockBackDamage(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 11));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 11);
    p->mode[2] = 0;
    VELOCITY(p)->x = PIXEL(1);
    VELOCITY(p)->y = -PIXEL(3);
    if (p->attackedFromRight) {
      VELOCITY(p)->x = -VELOCITY(p)->x;
    }
    Hitbox_SetDefs(&p->body, &sBlizzackHitboxDefs[0]);
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(3) / 8;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (p->elfx == NULL) {
      p->mode[1] = 20, p->mode[2] = 1;
    }
  } else {
    p->pos.x += VELOCITY(p)->x;
  }
}

// リコイルロッドで吹き飛んだあと起き上がる
static void Blizzack_StandUp(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 14));
    p->link->mode[2] = 1;
    ((BlizzackSub*)p->link)->spriteAnimID = MOTION(OM100_BLIZZACK_HORNS, 13);
    p->mode[2] = 0;
    p->work[2] = 8;
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 2, p->mode[2] = 1;
  }
}

// 倒されたら角を消し, 斬られていれば煙を出して Death2 へ, そうでなければ Death1 へ進む
static void Blizzack_Death0(Blizzack* p) {
  if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
    gStageRun.missionStatus &= ~MISSION_STAY;
    gStageRun.missionStatus |= MISSION_SUCCESS;
  }
  StopSound(p->se);
  p->mode[2] = 0;
  p->work[2] = 0;
  p->attackedFromRight = pZero2->pos.x > p->pos.x;
  SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 11));
  UpdateSpriteAnimation(p);
  if ((p->body).status & BODY_STATUS_SLASHED) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(28);
    CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), p->attackedFromRight);
    p->mode[1] = 2;
  } else {
    p->mode[1] = 1;
  }
  p->mode[2] = 1;
  p->link->mode[3] = 1;
  EXIT_BODY(p);
}

// 倒れたまま合図を待って爆発し, 爆発が終わったら消える
static void Blizzack_Death1(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 11));
    VELOCITY(p)->y = 0;
    p->work[2] = 0;
    p->mode[2] = 0;
    p->mode[3] = 0;
  }
  UpdateSpriteAnimation(p);
  switch (p->mode[3]) {
    case 0: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        Coords32 c;
        c.x = PIXEL(6);
        c.y = -PIXEL(24);
        p->link = CreateBossExplosion((Entity*)p, &c);
        p->mode[3]++;
      }
      break;
    }
    case 1: {
      if ((p->link)->mode[0] >= 2) {
        gStageRun.vm.active |= VM_FLAG1;
        p->work[2] = 32;
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      if (--p->work[2] == 0xFF) {
        p->flags &= ~DISPLAY;
        p->mode[3]++;
      }
      break;
    }
  }
}

// 真っ二つにされて上半身が滑り, 合図を待って爆発し, 爆発が終わったら消える
static void Blizzack_Death2(Blizzack* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM180_BLIZZACK, 12));
    SET_FACING_2(p, p->attackedFromRight);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(0.125);
      UNK_COORD(p)->x = -1;
    } else {
      VELOCITY(p)->x = -PIXEL(0.125);
      UNK_COORD(p)->x = 1;
    }
    p->work[2] = 32;
    p->mode[2] = 0;
    p->mode[3] = 0;
    CreateBlizzackSub((Entity*)p, BLIZZACK_SUB_LOWER_BODY, (p->flags & X_FLIP) != 0);
    p->link = NULL;
    PlaySound(SE_LIGHT);
  }
  UpdateSpriteAnimation(p);
  switch (p->mode[3]) {
    case 0: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (--p->work[2] == 0xFF) {
        p->mode[3]++;
      }
      break;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        Coords32 c;
        c.x = PIXEL(14);
        c.y = -PIXEL(24);
        p->link = CreateBossExplosion((Entity*)p, &c);
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      if ((p->link)->mode[0] >= 2) {
        gStageRun.vm.active |= VM_FLAG1;
        p->work[2] = 32;
        p->mode[3]++;
      }
      break;
    }
    case 3: {
      if (--p->work[2] == 0xFF) {
        p->flags &= ~DISPLAY;
        p->mode[3]++;
      }
      break;
    }
  }
}

// 壁から 32 ピクセル以内に入ったら前のフレームの x に戻す
static void Blizzack_ClampX(Blizzack* p) {
  if ((p->pos.x < p->leftWallX + PIXEL(32)) || (p->pos.x > p->rightWallX - PIXEL(32))) {
    p->pos.x = p->lastX;
  }
  p->lastX = p->pos.x;
}

static void Blizzack_Appear(Blizzack* p);
static void Blizzack_Roar(Blizzack* p);
static void Blizzack_ChooseNextMode(Blizzack* p);
static void Blizzack_Wait(Blizzack* p);
static void Blizzack_PrepareJump(Blizzack* p);
static void Blizzack_Jump(Blizzack* p);
static void Blizzack_Stamp(Blizzack* p);
static void Blizzack_StartBlizzard(Blizzack* p);
static void Blizzack_Blizzard(Blizzack* p);
static void Blizzack_EndBlizzard(Blizzack* p);
static void Blizzack_StartDoubleBlizzard(Blizzack* p);
static void Blizzack_DoubleBlizzard(Blizzack* p);
static void Blizzack_EndDoubleBlizzard(Blizzack* p);
static void Blizzack_BombJump(Blizzack* p);
static void Blizzack_Bomb(Blizzack* p);
static void Blizzack_BombFall(Blizzack* p);
static void Blizzack_BombStamp(Blizzack* p);
static void Blizzack_HornMissile(Blizzack* p);
static void Blizzack_EndHornMissile(Blizzack* p);
static void Blizzack_KnockBackDamage(Blizzack* p);
static void Blizzack_StandUp(Blizzack* p);

// clang-format off
static const BlizzackFunc sBlizzackUpdates[21] = {
    Blizzack_Appear,
    Blizzack_Roar,
    Blizzack_ChooseNextMode,
    Blizzack_Wait,
    Blizzack_PrepareJump,
    Blizzack_Jump,
    Blizzack_Stamp,
    Blizzack_StartBlizzard,
    Blizzack_Blizzard,
    Blizzack_EndBlizzard,
    Blizzack_StartDoubleBlizzard,
    Blizzack_DoubleBlizzard,
    Blizzack_EndDoubleBlizzard,
    Blizzack_BombJump,
    Blizzack_Bomb,
    Blizzack_BombFall,
    Blizzack_BombStamp,
    Blizzack_HornMissile,
    Blizzack_EndHornMissile,
    Blizzack_KnockBackDamage,
    Blizzack_StandUp,
}; // 0x08364B50
// clang-format on

static void Blizzack_Death0(Blizzack* p);
static void Blizzack_Death1(Blizzack* p);
static void Blizzack_Death2(Blizzack* p);

static const BlizzackFunc sBlizzackDeads[3] = {
    Blizzack_Death0,
    Blizzack_Death1,
    Blizzack_Death2,
};

static const HitboxDef sBlizzackHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     hitzone : 8,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(24), PIXEL(34), PIXEL(48)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(24), PIXEL(34), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     hitzone : 8,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), -PIXEL(24), PIXEL(50), PIXEL(48)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 8,
     remaining : 0,
     range : {PIXEL(8), -PIXEL(24), PIXEL(50), PIXEL(48)},
     },
};  // 0x08364BB0

static const Coords32 sBlizzackElementCoord = {PIXEL(0), -PIXEL(24)};  // 0x08364C10
