#include "boss.h"
#include "element.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "mod.h"
#include "palette_animation.h"
#include "progress.h"
#include "random.h"
#include "stagerun.h"
#include "system_data.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"

typedef struct BeeServer {
  HITBOX_ENTITY_HDR;    // 0x00
  Entity* elfx;         // 0xB4, Element FX
  s16 shakeX;           // 0xB8, リコイルロッドで叩かれたときの横揺れ, 毎フレーム符号を反転しながら減衰する
  s16 mellnetCooldown;  // 0xBA, リコイルロッドで叩かれて Mellnet を出してから次に出せるまでのフレーム数
  s32 baseX;            // 0xBC, 揺れていないときの x 座標
  u8 unk_c0[36];        // 0xC0
} BeeServer;
static_assert(sizeof(BeeServer) == sizeof(Boss));

typedef void (*BeeServerFunc)(BeeServer*);

static const HitboxDef sBeeServerHitboxDefs[8];
static const BeeServerFunc sBeeServerUpdates1[4];
static const BeeServerFunc sBeeServerUpdates2[4];
static const BeeServerFunc sBeeServerDeads[1];
static const Coords32 sBeeServerElfxOffset;
static const u8 sBeeServerInitModes[4];
static const u8 sBeeServerOpenHitboxes[5];
static const u8 sBeeServerMellnetCounts[5];
static const u8 sBeeServerCloseHitboxes[5];

void CreateBeeServerHoney(s32, s32);
void CreateMellnet(s32, s32, u8);

static void BeeServer_Init(BeeServer* p);
static void BeeServer_Update(BeeServer* p);
static void BeeServer_Die(BeeServer* p);

const BossRoutine gBeeServerRoutine = {
    [ENTITY_INIT] = (void*)BeeServer_Init,
    [ENTITY_UPDATE] = (void*)BeeServer_Update,
    [ENTITY_DIE] = (void*)BeeServer_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void BeeServer_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

static bool8 BeeServer_CheckDeath(BeeServer* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    BeeServer_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void BeeServer_Init(BeeServer* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sBeeServerInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_BEE_SERVER)) {
    ResetBossBody((void*)p, &sBeeServerHitboxDefs[0], 48);
  } else {
    ResetBossBody((void*)p, &sBeeServerHitboxDefs[0], 32);
  }
  HitboxBody_SetOnHit(BeeServer_OnHit, &p->body);
  p->elfx = NULL;
  // FAKEMATCH(staged-store)
  p->pos.x = p->pos.x >> 8;
  p->pos.x = (p->pos.x / 240) * PIXEL(240) + PIXEL(120);
  p->pos.y = p->pos.y >> 8;
  p->pos.y = (p->pos.y / 160) * PIXEL(160) + PIXEL(56);
  LOAD_OBJECT_GRAPHIC(OM070_BEESERVER);
  LOAD_OBJECT_GRAPHIC(OM071_MELLNET);
  p->baseX = p->pos.x;
  p->shakeX = 0;
  p->mellnetCooldown = 0;
  BeeServer_Update(p);
}

// 叩かれた揺れを減衰させながら x に反映し, 倒されていなければモードごとの処理を進める
static void BeeServer_Update(BeeServer* p) {
  s32 dx;
  if (p->elfx != NULL && Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
  }
  dx = p->shakeX;
  if (!((dx >= -PIXEL(1)) && (dx <= PIXEL(1)))) {
    p->shakeX = -p->shakeX;
    p->shakeX = Q8_MUL(p->shakeX, Q8(0.94));
  } else {
    p->shakeX = 0;
  }
  p->pos.x = p->baseX;
  p->pos.x += p->shakeX;
  if (p->mellnetCooldown != 0) p->mellnetCooldown--;
  if (!BeeServer_CheckDeath(p)) {
    (sBeeServerUpdates1[p->mode[1]])(p);
    (sBeeServerUpdates2[p->mode[1]])(p);
    StepPaletteAnimation(PANIM_69);
  }
}

static void BeeServer_Die(BeeServer* p) { (sBeeServerDeads[p->mode[1]])(p); }

static void nop_0804d0a0(BeeServer* p) {}

// 炎属性の攻撃を受けたら燃えるエフェクトを出し, リコイルロッドで叩かれたら揺らす
static void BeeServer_ApplyElementHit(BeeServer* p) {
  if (((p->body).status & BODY_STATUS_WHITE) && (p->body).hitElement == ELEMENT_FLAME) {
    p->elfx = Element_ApplyEffect(18, (HitboxEntity*)p, &sBeeServerElfxOffset);
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_HIT_NO_DAMAGE)) == (BODY_STATUS_RECOILED | BODY_STATUS_HIT_NO_DAMAGE)) {
    p->shakeX = -PIXEL(4);
  }
}

// 閉じたまま待つ, リコイルロッドで叩かれると Mellnet を 1 匹出し, しばらくしたら開く
void BeeServer_Closed(BeeServer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBeeServerHitboxDefs[1]);
      p->work[2] = 255;
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->mellnetCooldown == 0 && ((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_HIT_NO_DAMAGE)) == (BODY_STATUS_RECOILED | BODY_STATUS_HIT_NO_DAMAGE)) {
        u32 r;
        s32 x, dy;
        p->mellnetCooldown = 120;
        // 上下どちらかの 32px 離れた位置に, 左右どちらかの向きで出す
        r = RANDOM(gRng) & 3;
        x = p->pos.x;
        // IDIOM(plus-minus-n)
        dy = (r >> 1) * PIXEL(64) - PIXEL(32);
        CreateMellnet(x, p->pos.y + dy, r & 1);
      }
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 登場演出, スクリプトが終わったら閉じた待機に移る
static void BeeServer_Appear(BeeServer* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 0));
      StartPaletteAnimation(PANIM_69, (GetEntityPaletteID(p) << 5) | 0x200);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 開いて Mellnet を出し (壊した Eye Cannon が多いほど少ない), しばらく開いたままでからハチミツ弾に移る
// 残差は Mellnet の数で回すループだけ: gcc が逆向きに数える (原典は毎回表を読み直して i と比べる), Mellnet の y は x と dy を原典が計算する順にローカルに受けると一致
// Tier A (for/while, 式の分け方, 表を非 static) と Eye Cannon の数え方 (三項演算子で一致) は試済
NON_MATCH void BeeServer_Open(BeeServer* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      u8 n;
      u8 slots[4];
      s32 i, j;
      PlaySound(SE_RBASE_PRE_DOOR);
      n = FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_0_DESTROYED) ? 1 : 0;
      n += FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_1_DESTROYED) ? 1 : 0;
      n += FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_2_DESTROYED) ? 1 : 0;
      n += FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_3_DESTROYED) ? 1 : 0;
      if (sBeeServerMellnetCounts[n] == 4) {
        slots[0] = slots[1] = slots[2] = slots[3] = TRUE;
      } else {
        j = 0;
        slots[0] = slots[1] = slots[2] = slots[3] = FALSE;
        for (i = 0; i < sBeeServerMellnetCounts[n]; i++) {
          do {
            j++;
            j += RANDOM(gRng) % 3;
            j %= 4;
          } while (slots[j]);
          slots[j] = TRUE;
        }
      }
      for (i = 0; i < 4; i++) {
        if (slots[i]) {
          s32 x = p->pos.x;
          // IDIOM(plus-minus-n)
          s32 dy = ((i >> 1) & 1) * PIXEL(64) - PIXEL(32);
          CreateMellnet(x, p->pos.y + dy, i & 1);
        }
      }
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sBeeServerHitboxDefs[sBeeServerOpenHitboxes[p->motion.cmdIdx]]);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 2));
      p->work[2] = 128;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/BeeServer_Open.inc");
#endif
}

// ハチミツ弾を撃ちながら閉じる
static void BeeServer_ShootHoney(BeeServer* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_RBASE_PRE_DOOR);
      CreateBeeServerHoney(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(OM070_BEESERVER, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sBeeServerHitboxDefs[sBeeServerCloseHitboxes[p->motion.cmdIdx]]);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 撃破演出, 煙を出しながら点滅して消え, アイテムを落としてスクリプトに知らせる
static void BeeServer_Death(BeeServer* p) {
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_69);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->flags |= DISPLAY;
      p->work[2] = 255;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] % 8 == 0) {
        Coords32 c;
        // FAKEMATCH(plus-minus-n)
        s32 x = p->pos.x - PIXEL(32);
        c.x = RANDOM(gRng) % PIXEL(64) + x;
        // FAKEMATCH(plus-minus-n)
        c.y = p->pos.y - PIXEL(46);
        c.y += RANDOM(gRng) % PIXEL(92);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      }
      if (p->work[2] % 20 == 0) {
        PlaySound(SE_ENEMY_EXPLODE);
      }
      if (p->work[2] < 128) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) {
        TryDropItem(12, &p->pos);
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void BeeServer_ApplyElementHit(BeeServer* p);
static void nop_0804d0a0(BeeServer* p);

static const BeeServerFunc sBeeServerUpdates1[4] = {
    BeeServer_ApplyElementHit,
    nop_0804d0a0,
    BeeServer_ApplyElementHit,
    BeeServer_ApplyElementHit,
};

void BeeServer_Closed(BeeServer* p);
static void BeeServer_Appear(BeeServer* p);
void BeeServer_Open(BeeServer* p);
static void BeeServer_ShootHoney(BeeServer* p);

static const BeeServerFunc sBeeServerUpdates2[4] = {
    BeeServer_Closed,
    BeeServer_Appear,
    BeeServer_Open,
    BeeServer_ShootHoney,
};  // 0x08363244

static void BeeServer_Death(BeeServer* p);

static const BeeServerFunc sBeeServerDeads[1] = {
    BeeServer_Death,
};  // 0x08363254

static const HitboxDef sBeeServerHitboxDefs[8] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(55), PIXEL(84)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(55), PIXEL(84)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(55), PIXEL(88)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(55), PIXEL(94)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(22), PIXEL(55), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(35), PIXEL(55), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(7), PIXEL(55), PIXEL(19)},
     },
};  // 0x08363258

static const u8 sBeeServerInitModes[4] = {1, 0, 0, 0};  // 0x08363318

static const Coords32 sBeeServerElfxOffset = {PIXEL(0), PIXEL(0)};  // 0x0836331c

// 開くアニメーションのコマ (cmdIdx) ごとに使う sBeeServerHitboxDefs の添字
static const u8 sBeeServerOpenHitboxes[5] = {2, 3, 4, 5, 5};  // 0x08363324

// 開いたときに出す Mellnet の数, 壊した Eye Cannon の数 (FLAG_EYE_CANNON_n_DESTROYED が立っている数, 0〜4) で引く
// Eye Cannon の破壊数は兵器再生工場のミッションスコアの評価項目でもあるので, ちゃんと壊して進むと Bee Server が弱くなる
static const u8 sBeeServerMellnetCounts[5] = {4, 3, 3, 2, 2};  // 0x08363329

// 閉じるアニメーションのコマ (cmdIdx) ごとに使う sBeeServerHitboxDefs の添字
static const u8 sBeeServerCloseHitboxes[5] = {5, 5, 4, 3, 2};  // 0x0836332e
