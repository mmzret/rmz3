#include "boss.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "quake.h"
#include "random.h"
#include "score.h"
#include "stage/anatre_forest.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef struct Hanumachine {
  HITBOX_ENTITY_HDR;        // 0x00
  s32 leftWallX;            // 0xB4, 部屋の左の壁の x
  s32 rightWallX;           // 0xB8, 部屋の右の壁の x
  bool8 attackedFromRight;  // 0xBC, 最後に攻撃してきた相手が右にいる
  u8 actionCount;           // 0xBD, 技を選んだ回数, 偶数回目は actionCount / 2 番の技を順に, 奇数回目は乱数で選ぶ
  bool8 stoppedAtPit;       // 0xBE, 走っていて足場の切れ目で止まった, 立っている間は走りの代わりに堕裂棍を選ぶ, ファイアバウンドで着地すると戻す
  u8 unk_bf;                // 0xBF
  s32 jumpY;                // 0xC0, ファイアバウンドで玉を解いて跳んだときの y, ここより下で床に着いたら着地する
  Entity* elfx;             // 0xC4, Element Effect
  Coords32 prevCoord;       // 0xC8, このフレームで動く前の座標
  u8 unk_d0[20];            // 0xD0
} Hanumachine;
static_assert(sizeof(Hanumachine) == sizeof(Boss));

typedef void (*HanumachineFunc)(Hanumachine*);

static const HitboxDef sHanumachineHitboxDefs[];
static const Coords32 sHanumachineElementCoord;
static const HanumachineFunc sHanumachineUpdates1[30];
static const HanumachineFunc sHanumachineUpdates2[30];
void Hanumachine_Die(Hanumachine* p);
static void Hanumachine_Update(Hanumachine* p);
static void Hanumachine_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

void CreateHanumachineProj(Entity* e, u8 a1, u8 a2);
void CreateHanumachineBomb(Entity* parent, u8 n, u8 xflip);
Enemy* CreateHanumachineNecro(Boss* hanu);

static TileAttr Hanumachine_GetWallAttr(Hanumachine* p, s32 dx, s32 dy);

static void Hanumachine_Init(Hanumachine* p) {
  s32 y;
  LOAD_OBJECT_GRAPHIC(OM106_HANUMACHINE_OBJ);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 0));
  SET_FACING_2(p, FALSE);
  p->actionCount = 0;
  p->stoppedAtPit = 0;
  ResetBossBody((void*)p, &sHanumachineHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Hanumachine_OnHit, &p->body);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  p->leftWallX = Collision_FindLeftWallX(p->pos.x, y);
  p->rightWallX = Collision_FindRightWallX(p->pos.x, y);
  p->elfx = NULL;
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  Hanumachine_Update(p);
}

static void Hanumachine_Update(Hanumachine* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    Hanumachine_Die(p);
    return;
  }
  (p->prevCoord).x = p->pos.x;
  (p->prevCoord).y = p->pos.y;
  if (p->mode[1] != 29 && ((p->body).status & (BODY_STATUS_WHITE | BODY_STATUS_RECOILED)) == (BODY_STATUS_WHITE | BODY_STATUS_RECOILED)) {
    if (Hanumachine_GetWallAttr(p, 0, 0) == 0) {
      p->mode[1] = 29, p->mode[2] = 0;
    }
  }
  if (((p->body).status & BODY_STATUS_WHITE) && (p->elfx == NULL)) {
    p->elfx = (void*)Element_ApplyEffect(28, (HitboxEntity*)p, &sHanumachineElementCoord);
  }
  if (Element_IsEffectDone(p->elfx)) p->elfx = NULL;
  if (sHanumachineUpdates2[p->mode[1]] != NULL) (sHanumachineUpdates2[p->mode[1]])(p);
  (sHanumachineUpdates1[p->mode[1]])(p);
}

// 倒されたときの演出, 斬撃なら体を分けて (HanumachineNecro) 滑って止まり, スクリプトの合図で爆発して消える
// 残差1命令, 爆発位置 c2 の y を書くとき原典は &c2 を r0 に作って r1 へ写す (こちらは直接 r1)
// Tier A (三項演算子, カンマ代入, 配列, (&c2)->y, ポインタ変数) と Tier C (宣言の位置) は試済
NON_MATCH void Hanumachine_Die(Hanumachine* p) {
#ifdef NONMATCHING_C
  Coords32 c, c2;
  if (p->mode[2] == 0) {
    u32* status = &(p->body).status;
    if (*status & BODY_STATUS_SLASHED) {
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(16);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), p->attackedFromRight);
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 3));
      if (p->flags & X_FLIP) {
        VELOCITY(p)->x = PIXEL(1) / 4;
        UNK_COORD(p)->x = -1;
      } else {
        VELOCITY(p)->x = -PIXEL(1) / 4;
        UNK_COORD(p)->x = 1;
      }
      PlaySound(SE_LIGHT);
      CreateHanumachineNecro((Boss*)p);
      p->mode[1] = 0;
      p->mode[3] = 0;
    } else {
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 15));
      p->mode[1] = 1;
      p->mode[3] = 1;
      p->work[2] = 64;
    }
    PlaySound(SE_HANU_VOICE_1);
    EXIT_BODY(p);
    if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      gStageRun.missionStatus |= MISSION_SUCCESS;
    }
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (VELOCITY(p)->x == 0) p->mode[1]++;
      break;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        if (p->mode[3] != 0) {
          c2.x = PIXEL(12);
        } else {
          c2.x = PIXEL(21);
        }
        c2.y = -PIXEL(18);
        p->link = CreateBossExplosion((Entity*)p, &c2);
        p->mode[1]++;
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
#else
  INCFUNC("asm/func/Hanumachine_Die.inc");
#endif
}

// 足元に床がなければ落下 (Mode25) に移る
static void Hanumachine_FallIfNotGrounded(Hanumachine* p) {
  if (Collision_PushOutUp(p->pos.x, p->pos.y + 1) == 0) {
    p->mode[1] = 25, p->mode[2] = 0;
  }
}

// 戦闘前の会話が始まるまで立って待つ
static void Hanumachine_WaitForScript(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 0));
    p->mode[2]++;
    p->mode[3] = 0;
  }
  UpdateSpriteAnimation(p);
  if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 戦闘開始時の演出, 名乗りを上げて構え, スクリプトが終わったら技選びに移る
static void Hanumachine_Appear(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 16));
    PlaySound(SE_HANU_VOICE_3);
    p->work[2] = 160;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->mode[2] == 1) {
    if (--p->work[2] == 0xFF) {
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 22));
      UpdateSpriteAnimation(p);
      p->mode[2]++;
    }
  } else if (p->mode[2] == 2) {
    if (IsSpriteAnimEnd(p)) {
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 0));
      UpdateSpriteAnimation(p);
      p->mode[2]++;
    }
  }
  if (!(gStageRun.vm.active & VM_ACTIVE)) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 次の技を選ぶ, ブロックが壊れて部屋の形が変わっていたらファイアバウンド, A ランク以上なら焔昇猿舞も選ぶ
static void Hanumachine_ChooseNextMode(Hanumachine* p) {
  u8 n;
  UpdateSpriteAnimation(p);
  if (p->leftWallX != Collision_FindLeftWallX(p->pos.x, p->pos.y) || p->rightWallX != Collision_FindRightWallX(p->pos.x, p->pos.y)) {
    p->mode[1] = 13, p->mode[3] = 0, p->mode[2] = 0;
    return;
  }
  if (p->actionCount & 1) {
    if ((gScore.total)->rank > RANK_B) {
      n = RANDOM(gRng) & 7;
    } else {
      n = RANDOM(gRng) % 7;
    }
  } else {
    n = p->actionCount >> 1;
  }
  switch (n) {
    case 0: {
      p->mode[1] = 13, p->mode[3] = 1;
      break;
    }
    case 1: {
      p->mode[1] = 8;
      break;
    }
    case 2: {
      p->mode[1] = 10;
      break;
    }
    case 3: {
      if (p->stoppedAtPit != 0) {
        p->mode[1] = 22;
      } else {
        p->mode[1] = 4;
      }
      break;
    }
    case 4: {
      p->mode[1] = 13, p->mode[3] = 0;
      break;
    }
    case 5: {
      p->mode[1] = 22;
      break;
    }
    case 6: {
      p->mode[1] = 25;
      break;
    }
    case 7: {
      p->mode[1] = 19;
      break;
    }
  }
  p->actionCount++;
  if ((gScore.total)->rank > RANK_B) {
    if (p->actionCount > 15) p->actionCount = 0;
  } else {
    if (p->actionCount > 13) p->actionCount = 0;
  }
  p->mode[2] = 0;
}

static void Hanumachine_Neutral(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 0));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[0]);
    p->mode[2]++;
    p->work[2] = 32;
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// 四つ足でゼロへ走り, 追い越すか足場の切れ目で止まる, 壁に着いたら壁を駆け上がる
// 命令数は一致, 残差は壁との比較の前で x を r3 に写す mov の位置のみ (原典は壁の x を読んだあと)
// Tier A (x を変数に取る, 端の x を別変数にする, 代入順, 比較の左右, else 側での代入) と Tier C (宣言順) は試済
NON_MATCH void Hanumachine_Dash(Hanumachine* p) {
#ifdef NONMATCHING_C
  u8 flip;
  s32 x, edge;
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 1));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[2]);
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(3.5);
    } else {
      VELOCITY(p)->x = -PIXEL(3.5);
    }
    PlaySound(SE_HANU_VOICE_1);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  flip = p->flags & X_FLIP;
  if (flip) {
    if (!Collision_GetAttrAt(p->pos.x + PIXEL(16), p->pos.y + PIXEL(16))) {
      p->mode[1] = 3, p->mode[2] = 0;
      p->stoppedAtPit = TRUE;
    }
    edge = p->pos.x + PIXEL(16);
    x = p->pos.x;
    if (edge > p->rightWallX) {
      p->mode[1] = 5, p->mode[2] = 0;
    } else if (x - PIXEL(32) > pZero2->pos.x) {
      p->mode[1] = 3, p->mode[2] = 0;
    } else {
      p->pos.x = x + VELOCITY(p)->x;
    }
  } else {
    if (!Collision_GetAttrAt(p->pos.x - PIXEL(16), p->pos.y + PIXEL(16))) {
      p->mode[1] = 3, p->mode[2] = 0;
      p->stoppedAtPit = TRUE;
    }
    edge = p->pos.x - PIXEL(16);
    x = p->pos.x;
    if (edge < p->leftWallX) {
      p->mode[1] = 5, p->mode[2] = 0;
    } else if (x + PIXEL(32) < pZero2->pos.x) {
      p->mode[1] = 3, p->mode[2] = 0;
    } else {
      p->pos.x = x + VELOCITY(p)->x;
    }
  }
#else
  INCFUNC("asm/func/Hanumachine_Dash.inc");
#endif
}

// 壁に張り付いて駆け上がり, 天井に近づくか時間が経ったら壁を蹴る
static void Hanumachine_ClimbWall(Hanumachine* p) {
  if (p->mode[2] == 0) {
    EnableSpriteAnimation_Rotatable(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 1));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[4]);
    p->angle = 0x40;
    VELOCITY(p)->y = -PIXEL(3.5);
    if (p->flags & X_FLIP) {
      p->pos.x = p->rightWallX;
      UNK_COORD(p)->x = p->pos.x - PIXEL(16);
    } else {
      p->pos.x = p->leftWallX;
      UNK_COORD(p)->x = p->pos.x + PIXEL(16);
      VELOCITY(p)->y = -PIXEL(3.5);
    }
    p->pos.y -= PIXEL(22);
    p->work[2] = 128;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  if (--p->work[2] == 0xFF || Collision_GetAttrAt(UNK_COORD(p)->x, p->pos.y - PIXEL(48))) {
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// 壁を蹴って反対向きに跳び, 床に着いたら着地する
static void Hanumachine_WallJump(Hanumachine* p) {
  if (p->mode[2] == 0) {
    p->angle = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 6));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[6]);
    SET_FACING_2(p, !(p->flags & X_FLIP));
    if (p->flags & X_FLIP) {
      p->pos.x += PIXEL(10);
      UNK_COORD(p)->x = PIXEL(10);
      VELOCITY(p)->x = PIXEL(2);
    } else {
      p->pos.x -= PIXEL(10);
      UNK_COORD(p)->x = -PIXEL(10);
      VELOCITY(p)->x = -PIXEL(2);
    }
    VELOCITY(p)->y = -PIXEL(3);
    p->pos.y += PIXEL(22);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 着地して待機に戻る, 堕裂棍のあとは棒を収める着地になる
static void Hanumachine_Land(Hanumachine* p) {
  if (p->mode[2] == 0) {
    if (((p->spriteID << 8) | p->motion.id) == MOTION(CM181_HANUMACHINE, 20)) {
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 21));
    } else {
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 7));
    }
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[8]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 0;
  }
}

// ミニハヌマシーン, ゼロのほうを向いて小さな分身 (HanumachineBomb) を 3 体出す
static void Hanumachine_MiniHanus(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 10));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    p->work[2] = 20;
    p->work[3] = 3;
    PlaySound(SE_HANU_VOICE_2);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->work[2] == 0) {
    CreateHanumachineBomb((Entity*)p, p->work[3] - 1, (p->flags >> 4) & 1);
    p->work[2] = 8;
    p->work[3]--;
  } else {
    p->work[2]--;
  }
  if (p->work[3] == 0) {
    p->mode[1] = 9, p->mode[2] = 0;
  }
}

// ミニハヌマシーンを出し終えた構えを解いて待機に戻る
static void Hanumachine_MiniHanusEnd(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 11));
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 0;
  }
}

// テイルファイアのためにゼロのほうを向いて跳び上がる
static void Hanumachine_TailFireJump(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 8));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    VELOCITY(p)->y = -PIXEL(4.5);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 11, p->mode[2] = 0;
  }
}

// テイルファイア, 宙で回転しながら尻尾の炎を 3 方向へ撃つ
static void Hanumachine_TailFire(Hanumachine* p) {
  if (p->mode[2] == 0) {
    EnableSpriteAnimation_Rotatable(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 9));
    p->pos.y -= PIXEL(16);
    p->work[2] = 48;
    p->work[3] = 0;
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[10]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->flags & X_FLIP) {
    if (p->work[2] == 32) {
      CreateHanumachineProj((Entity*)p, 0, 0x50);
      PlaySound(SE_HANU_TAILFIRE_SE);
    } else if (p->work[2] == 16) {
      CreateHanumachineProj((Entity*)p, 0, 0x40);
      PlaySound(SE_HANU_TAILFIRE_SE);
    } else if (p->work[2] == 0) {
      CreateHanumachineProj((Entity*)p, 0, 0x30);
      PlaySound(SE_HANU_TAILFIRE_SE);
    }
  } else {
    if (p->work[2] == 32) {
      CreateHanumachineProj((Entity*)p, 0, 0xB0);
      PlaySound(SE_HANU_TAILFIRE_SE);
    } else if (p->work[2] == 16) {
      CreateHanumachineProj((Entity*)p, 0, 0xC0);
      PlaySound(SE_HANU_TAILFIRE_SE);
    } else if (p->work[2] == 0) {
      CreateHanumachineProj((Entity*)p, 0, 0xD0);
      PlaySound(SE_HANU_TAILFIRE_SE);
    }
  }
  p->work[3] += 16;
  p->angle = p->work[3];
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 12, p->mode[2] = 0;
  }
}

// テイルファイアを撃ち終えたらゼロのほうを向いて落ち, 床に着いたら着地する
static void Hanumachine_TailFireFall(Hanumachine* p) {
  if (p->mode[2] == 0) {
    CreateHanumachineProj((Entity*)p, 2, (p->flags & X_FLIP) != 0);
    p->angle = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 6));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    p->pos.y += PIXEL(16);
    VELOCITY(p)->y = 0;
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[6]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// ファイアバウンドの始め, 「ムッキー!」と叫んでゼロから離れるように跳ぶ
static void Hanumachine_FireBoundJump(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 6));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(1.5);
      UNK_COORD(p)->x = -PIXEL(16);
    } else {
      VELOCITY(p)->x = PIXEL(1.5);
      UNK_COORD(p)->x = PIXEL(16);
    }
    VELOCITY(p)->y = -PIXEL(3.75);
    p->work[2] = 14;
    PlaySound(SE_HANU_VOICE_3);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 14, p->mode[2] = 0;
  }
}

// ファイアバウンドで跳びながら体を丸めて炎の玉になる
static void Hanumachine_FireBoundCurl(Hanumachine* p) {
  if (p->mode[2] == 0) {
    GotoSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 12), 2, 5);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 15, p->mode[2] = 0;
  }
}

// ファイアバウンド, 炎の玉になって横へ転がり, 壁に当たったらブロックを壊して部屋を揺らす
static void Hanumachine_FireBound(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 13));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[12]);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(4);
      UNK_COORD(p)->x = PIXEL(16);
    } else {
      VELOCITY(p)->x = -PIXEL(4);
      UNK_COORD(p)->x = -PIXEL(16);
    }
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  if (Collision_GetAttrAt(p->pos.x + UNK_COORD(p)->x, p->pos.y)) {
    if (AnatreForest_IsBreakableBlock(p->pos.x + UNK_COORD(p)->x, p->pos.y)) {
      AnatreForest_BreakBlock(p->pos.x + UNK_COORD(p)->x, p->pos.y);
    }
    AppendQuake(5, &p->pos);
    PlaySound(SE_HANU_REFLECT);
    if (p->mode[3] == 0) {
      p->mode[1] = 16;
    } else {
      p->mode[1] = 17;
    }
    p->mode[2] = 0;
  }
}

// 壁に当たった炎の玉から元の姿に戻って跳ぶ, 部屋の形が変わっていたら (ブロックを壊したら) もう一度丸まる
static void Hanumachine_FireBoundUncurl(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 14));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[6]);
    SET_FACING_2(p, !(p->flags & X_FLIP));
    VELOCITY(p)->y = -PIXEL(4.5);
    VELOCITY(p)->x = 0;
    if (p->leftWallX == Collision_FindLeftWallX(p->pos.x, p->pos.y) && p->rightWallX == Collision_FindRightWallX(p->pos.x, p->pos.y)) {
      p->jumpY = p->pos.y;
      p->work[2] = 0xFF;
    } else {
      p->work[2] = 27;
    }
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (p->work[2] == 0xFF) {
    if (p->jumpY <= p->pos.y && Collision_GetAttrAt(p->pos.x, p->pos.y)) {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1] = 7, p->mode[2] = 0;
      p->stoppedAtPit = 0;
    }
  } else if (--p->work[2] == 0xFF) {
    p->mode[1] = 14, p->mode[2] = 0;
  }
}

// 炎の玉になって斜めに跳ね回り, 当たったブロックを壊す, 床で 2 回跳ねたら元の姿に戻る
static void Hanumachine_FireBounce(Hanumachine* p) {
  if (p->mode[2] == 0) {
    EnableSpriteAnimation_Rotatable(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 13));
    p->angle = 0x60;
    VELOCITY(p)->x = -VELOCITY(p)->x;
    VELOCITY(p)->y = -PIXEL(4);
    p->mode[3] = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    if (AnatreForest_IsBreakableBlock(p->pos.x, p->pos.y)) {
      AnatreForest_BreakBlock(p->pos.x, p->pos.y);
    }
    PlaySound(SE_HANU_REFLECT);
    AppendQuake(5, &p->pos);
    SET_FACING_2(p, !(p->flags & X_FLIP));
    p->pos.x -= VELOCITY(p)->x;
    VELOCITY(p)->x = -VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    if (AnatreForest_IsBreakableBlock(p->pos.x, p->pos.y)) {
      AnatreForest_BreakBlock(p->pos.x, p->pos.y);
    }
    PlaySound(SE_HANU_REFLECT);
    AppendQuake(5, &p->pos);
    SET_YFLIP_2(p, !(p->flags & Y_FLIP));
    p->pos.y -= VELOCITY(p)->y;
    VELOCITY(p)->y = -VELOCITY(p)->y;
    if (VELOCITY(p)->y < 0) p->mode[3]++;
  }
  if (p->mode[3] > 1) {
    p->mode[1] = 18, p->mode[2] = 0;
  }
}

// 跳ね回る炎の玉から元の姿に戻り, 進んでいた向きへ跳んで着地する
static void Hanumachine_FireBounceUncurl(Hanumachine* p) {
  if (p->mode[2] == 0) {
    p->angle = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    SET_FACING_2(p, VELOCITY(p)->x > 0);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 14));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[6]);
    VELOCITY(p)->y = -PIXEL(4.5);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(2);
      UNK_COORD(p)->x = PIXEL(16);
    } else {
      VELOCITY(p)->x = -PIXEL(2);
      UNK_COORD(p)->x = -PIXEL(16);
    }
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 焔昇猿舞 (A ランク以上), ゼロのほうを向いて炎を溜め, 棒を振りかぶる
static void Hanumachine_HomuraNoboriCharge(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 16));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    PlaySound(SE_HANU_VOICE_3);
    p->work[2] = 40;
    p->mode[3] = 0;
    p->mode[2]++;
  }
  if (p->mode[3] == 0) {
    if (--p->work[2] == 0xFF) {
      SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 17));
      p->mode[3]++;
    }
  } else if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 20, p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
}

// 焔昇猿舞, 炎の棒を回しながら斜め上へ昇り, 天井のブロックを壊す
static void Hanumachine_HomuraNobori(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 18));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[14]);
    if (p->flags & X_FLIP) {
      p->pos.x -= PIXEL(16);
      VELOCITY(p)->x = PIXEL(4);
      UNK_COORD(p)->x = PIXEL(48);
    } else {
      p->pos.x += PIXEL(16);
      VELOCITY(p)->x = -PIXEL(4);
      UNK_COORD(p)->x = -PIXEL(48);
    }
    VELOCITY(p)->y = -PIXEL(4);
    p->work[2] = 20;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 21, p->mode[2] = 0;
  } else {
    if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
      p->pos.x += VELOCITY(p)->x;
    }
    p->pos.y += VELOCITY(p)->y;
    if (Collision_GetAttrAt(p->pos.x + UNK_COORD(p)->x, p->pos.y - PIXEL(32))) {
      if (AnatreForest_IsBreakableBlock(p->pos.x + UNK_COORD(p)->x, p->pos.y - PIXEL(32))) {
        AnatreForest_BreakBlock(p->pos.x + UNK_COORD(p)->x, p->pos.y - PIXEL(32));
      }
      PlaySound(SE_HANU_REFLECT);
      AppendQuake(5, &p->pos);
      p->mode[1] = 21, p->mode[2] = 0;
    }
  }
}

// 焔昇猿舞で昇りきったあと, 後ろへ下がりながら落ちて着地する
static void Hanumachine_HomuraNoboriFall(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 19));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[6]);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(2);
    } else {
      VELOCITY(p)->x = -PIXEL(2);
    }
    VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 堕裂棍の始め, ゼロの真上にあるブロック列の中央へ向けて跳び上がる
static void Hanumachine_TaretsuKonJump(Hanumachine* p) {
  if (p->mode[2] == 0) {
    s32 x;
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 6));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    x = pZero2->pos.x - p->leftWallX;
    x = x / PIXEL(48) * PIXEL(48) + PIXEL(24);
    VELOCITY(p)->x = (p->leftWallX + x - p->pos.x) / 24;
    VELOCITY(p)->y = -PIXEL(6);
    if (VELOCITY(p)->x > 0) {
      UNK_COORD(p)->x = PIXEL(16);
    } else {
      UNK_COORD(p)->x = -PIXEL(16);
    }
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  if (!Hanumachine_GetWallAttr(p, 0, VELOCITY(p)->y)) {
    p->pos.y += VELOCITY(p)->y;
  }
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (VELOCITY(p)->y >= 0) {
    p->mode[1] = 23, p->mode[2] = 0;
  }
}

// 堕裂棍, 棒を下に立てて落ち, 棒が当たったら跳ね返り, 床に着いたら着地する
static void Hanumachine_TaretsuKon(Hanumachine* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 20));
    PlaySound(SE_HANU_VOICE_1);
    VELOCITY(p)->y = PIXEL(3);
    p->mode[3] = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->mode[3] == 0) {
    if (p->motion.cmdIdx > 2) p->mode[3]++;
  } else {
    p->pos.y += VELOCITY(p)->y;
    VELOCITY(p)->y += PIXEL(1) / 4;
    if ((p->body).status & BODY_STATUS_HIT) {
      p->mode[1] = 24, p->mode[2] = 0;
    } else if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1] = 7, p->mode[2] = 0;
    }
  }
}

// 堕裂棍の棒が当たって後ろへ跳ね返り, 床に着いたら着地する
static void Hanumachine_TaretsuKonRebound(Hanumachine* p) {
  if (p->mode[2] == 0) {
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(1.5);
      UNK_COORD(p)->x = -PIXEL(16);
    } else {
      VELOCITY(p)->x = PIXEL(1.5);
      UNK_COORD(p)->x = PIXEL(16);
    }
    VELOCITY(p)->y = -PIXEL(3.75);
    CreateHanumachineProj((Entity*)p, 3, 0);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 炎の急降下のために, ゼロがいるブロック列から 1 列半離れた上空へ跳ぶ, 足元の床が無くなったときもここに来る
static void Hanumachine_FireDiveJump(Hanumachine* p) {
  if (p->mode[2] == 0) {
    s32 x;
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 6));
    SET_FACING_2(p, p->pos.x < pZero2->pos.x);
    x = pZero2->pos.x - p->leftWallX;
    x = x / PIXEL(48) * PIXEL(48) + PIXEL(24);
    if (p->flags & X_FLIP) {
      x = p->leftWallX + x - PIXEL(72);
      if (x > p->rightWallX - PIXEL(24)) x = p->rightWallX - PIXEL(24);
    } else {
      x = p->leftWallX + x + PIXEL(72);
      if (x < p->leftWallX + PIXEL(24)) x = p->leftWallX + PIXEL(24);
    }
    VELOCITY(p)->x = (x - p->pos.x) / 28;
    if (VELOCITY(p)->x > 0) {
      UNK_COORD(p)->x = PIXEL(16);
    } else {
      UNK_COORD(p)->x = -PIXEL(16);
    }
    VELOCITY(p)->y = -PIXEL(7);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  if (!Hanumachine_GetWallAttr(p, 0, VELOCITY(p)->y)) {
    p->pos.y += VELOCITY(p)->y;
  }
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (VELOCITY(p)->y >= 0) {
    p->mode[1] = 26, p->mode[2] = 0;
  }
}

// 跳んだ頂点で体を丸めて炎の玉になる
static void Hanumachine_FireDiveCurl(Hanumachine* p) {
  if (p->mode[2] == 0) {
    GotoSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 12), 2, 5);
    VELOCITY(p)->x = 0;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 27, p->mode[2] = 0;
  }
}

// 炎の玉のまま斜め下へ突っ込み, 壁か床に当たったらブロックを壊して部屋を揺らす
static void Hanumachine_FireDive(Hanumachine* p) {
  TileAttr attr;
  if (p->mode[2] == 0) {
    EnableSpriteAnimation_Rotatable(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 13));
    p->angle = 0xE0;
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[12]);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(4);
    } else {
      VELOCITY(p)->x = -PIXEL(4);
    }
    VELOCITY(p)->y = PIXEL(4);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0) {
    if (AnatreForest_IsBreakableBlock(p->pos.x, p->pos.y)) {
      AnatreForest_BreakBlock(p->pos.x, p->pos.y);
    }
    PlaySound(SE_HANU_REFLECT);
    AppendQuake(5, &p->pos);
    p->pos.x -= VELOCITY(p)->x;
    p->mode[1] = 28, p->mode[2] = 0;
  } else {
    p->pos.y += VELOCITY(p)->y;
    if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
      if (AnatreForest_IsBreakableBlock(p->pos.x, p->pos.y)) {
        AnatreForest_BreakBlock(p->pos.x, p->pos.y);
      }
      PlaySound(SE_HANU_REFLECT);
      AppendQuake(5, &p->pos);
      p->pos.y -= VELOCITY(p)->y;
      p->mode[1] = 28, p->mode[2] = 0;
    }
  }
}

// 炎の急降下でぶつかったあと, 元の姿に戻って後ろへ跳ね, 床に着いたら着地する
static void Hanumachine_FireDiveRebound(Hanumachine* p) {
  if (p->mode[2] == 0) {
    p->angle = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 6));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[0]);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(1.5);
      UNK_COORD(p)->x = -PIXEL(16);
    } else {
      VELOCITY(p)->x = PIXEL(1.5);
      UNK_COORD(p)->x = PIXEL(16);
    }
    VELOCITY(p)->y = -PIXEL(3.75);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (!Hanumachine_GetWallAttr(p, UNK_COORD(p)->x, 0)) {
    p->pos.x += VELOCITY(p)->x;
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// リコイルロッドで攻撃してきた側と反対へ吹き飛び, 着地したら待機に戻る
static void Hanumachine_KnockBackDamage(Hanumachine* p) {
  s32 x;
  if (p->mode[2] == 0) {
    p->angle = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 2));
    Hitbox_SetDefs(&p->body, &sHanumachineHitboxDefs[0]);
    SET_FACING_2(p, p->attackedFromRight);
    if (p->flags & X_FLIP) {
      if (Collision_GetAttrAt(p->pos.x - PIXEL(18), p->pos.y - PIXEL(8))) {
        p->pos.x = Collision_FindLeftWallX(p->pos.x - PIXEL(18), p->pos.y - PIXEL(8)) + PIXEL(18);
      }
      VELOCITY(p)->x = -PIXEL(2);
      UNK_COORD(p)->x = -PIXEL(16);
    } else {
      if (Collision_GetAttrAt(p->pos.x + PIXEL(18), p->pos.y - PIXEL(8))) {
        p->pos.x = Collision_FindRightWallX(p->pos.x + PIXEL(18), p->pos.y - PIXEL(8)) - PIXEL(18);
      }
      VELOCITY(p)->x = PIXEL(2);
      UNK_COORD(p)->x = PIXEL(16);
    }
    VELOCITY(p)->y = -PIXEL(4);
    p->work[2] = 16;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  x = p->pos.x + VELOCITY(p)->x + UNK_COORD(p)->x;
  if (!Collision_GetAttrAt(x, p->pos.y)) {
    if (p->flags & X_FLIP) {
      if (x > p->leftWallX) p->pos.x += VELOCITY(p)->x;
    } else if (x < p->rightWallX) {
      p->pos.x += VELOCITY(p)->x;
    }
  }
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 3, p->mode[2] = 0;
  }
}

static void Hanumachine_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  if (body->hitStatus & BODY_STATUS_WHITE) {
    Entity* q = (Entity*)body->opponent->owner;
    Hanumachine* p = (Hanumachine*)body->owner;
    p->attackedFromRight = q->pos.x > p->pos.x;
  }
}

// dx だけ先の足元と 32 ドット上に壁があればその属性を返す, dy は使わない
static TileAttr Hanumachine_GetWallAttr(Hanumachine* p, s32 dx, s32 dy) {
  TileAttr attr;
  attr = Collision_GetAttrAt(p->pos.x + dx, p->pos.y);
  if (attr != 0) return attr;
  attr = Collision_GetAttrAt(p->pos.x + dx, p->pos.y - PIXEL(32));
  if (attr != 0) return attr;
  return 0;
}

static void Hanumachine_Init(Hanumachine* p);
static void Hanumachine_Update(Hanumachine* p);
void Hanumachine_Die(Hanumachine* p);

const BossRoutine gHanumachineRoutine = {
    [ENTITY_INIT] = (void*)Hanumachine_Init,
    [ENTITY_UPDATE] = (void*)Hanumachine_Update,
    [ENTITY_DIE] = (void*)Hanumachine_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Hanumachine_WaitForScript(Hanumachine* p);
static void Hanumachine_Appear(Hanumachine* p);
static void Hanumachine_ChooseNextMode(Hanumachine* p);
static void Hanumachine_Neutral(Hanumachine* p);
void Hanumachine_Dash(Hanumachine* p);
static void Hanumachine_ClimbWall(Hanumachine* p);
static void Hanumachine_WallJump(Hanumachine* p);
static void Hanumachine_Land(Hanumachine* p);
static void Hanumachine_MiniHanus(Hanumachine* p);
static void Hanumachine_MiniHanusEnd(Hanumachine* p);
static void Hanumachine_TailFireJump(Hanumachine* p);
static void Hanumachine_TailFire(Hanumachine* p);
static void Hanumachine_TailFireFall(Hanumachine* p);
static void Hanumachine_FireBoundJump(Hanumachine* p);
static void Hanumachine_FireBoundCurl(Hanumachine* p);
static void Hanumachine_FireBound(Hanumachine* p);
static void Hanumachine_FireBoundUncurl(Hanumachine* p);
static void Hanumachine_FireBounce(Hanumachine* p);
static void Hanumachine_FireBounceUncurl(Hanumachine* p);
static void Hanumachine_HomuraNoboriCharge(Hanumachine* p);
static void Hanumachine_HomuraNobori(Hanumachine* p);
static void Hanumachine_HomuraNoboriFall(Hanumachine* p);
static void Hanumachine_TaretsuKonJump(Hanumachine* p);
static void Hanumachine_TaretsuKon(Hanumachine* p);
static void Hanumachine_TaretsuKonRebound(Hanumachine* p);
static void Hanumachine_FireDiveJump(Hanumachine* p);
static void Hanumachine_FireDiveCurl(Hanumachine* p);
static void Hanumachine_FireDive(Hanumachine* p);
static void Hanumachine_FireDiveRebound(Hanumachine* p);
static void Hanumachine_KnockBackDamage(Hanumachine* p);

// clang-format off
static const HanumachineFunc sHanumachineUpdates1[30] = {
    Hanumachine_WaitForScript,
    Hanumachine_Appear,
    Hanumachine_ChooseNextMode,
    Hanumachine_Neutral,
    Hanumachine_Dash,
    Hanumachine_ClimbWall,
    Hanumachine_WallJump,
    Hanumachine_Land,
    Hanumachine_MiniHanus,
    Hanumachine_MiniHanusEnd,
    Hanumachine_TailFireJump,
    Hanumachine_TailFire,
    Hanumachine_TailFireFall,
    Hanumachine_FireBoundJump,
    Hanumachine_FireBoundCurl,
    Hanumachine_FireBound,
    Hanumachine_FireBoundUncurl,
    Hanumachine_FireBounce,
    Hanumachine_FireBounceUncurl,
    Hanumachine_HomuraNoboriCharge,
    Hanumachine_HomuraNobori,
    Hanumachine_HomuraNoboriFall,
    Hanumachine_TaretsuKonJump,
    Hanumachine_TaretsuKon,
    Hanumachine_TaretsuKonRebound,
    Hanumachine_FireDiveJump,
    Hanumachine_FireDiveCurl,
    Hanumachine_FireDive,
    Hanumachine_FireDiveRebound,
    Hanumachine_KnockBackDamage,
};
// clang-format on

static void Hanumachine_FallIfNotGrounded(Hanumachine* p);

// clang-format off
static const HanumachineFunc sHanumachineUpdates2[30] = {
    NULL,
    NULL,
    Hanumachine_FallIfNotGrounded,
    Hanumachine_FallIfNotGrounded,
    Hanumachine_FallIfNotGrounded,
    NULL,
    NULL,
    Hanumachine_FallIfNotGrounded,
    Hanumachine_FallIfNotGrounded,
    Hanumachine_FallIfNotGrounded,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    Hanumachine_FallIfNotGrounded,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
};
// clang-format on

static const HitboxDef sHanumachineHitboxDefs[22] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(13), PIXEL(19), PIXEL(31)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(19), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), -PIXEL(12), PIXEL(31), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(2), -PIXEL(12), PIXEL(31), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), -PIXEL(14), PIXEL(23), PIXEL(34)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(4), -PIXEL(14), PIXEL(23), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), -PIXEL(18), PIXEL(19), PIXEL(46)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(2), -PIXEL(18), PIXEL(19), PIXEL(46)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(10), PIXEL(36), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(10), PIXEL(36), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(42), PIXEL(42)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(42), PIXEL(42)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(2), PIXEL(22), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(2), PIXEL(22), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(18), -PIXEL(50), PIXEL(11), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(40), -PIXEL(41), PIXEL(11), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(11), -PIXEL(44), PIXEL(47), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), -PIXEL(13), PIXEL(21), PIXEL(33)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(2), -PIXEL(13), PIXEL(21), PIXEL(33)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(10), -PIXEL(16), PIXEL(8), PIXEL(65)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(22), PIXEL(26), PIXEL(33)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 7,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(22), PIXEL(26), PIXEL(33)},
     },
};  // 0x08364E38

static const Coords32 sHanumachineElementCoord = {PIXEL(0), -PIXEL(14)};
