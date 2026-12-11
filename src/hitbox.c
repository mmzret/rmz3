#include "hitbox.h"

#include "global.h"
#include "mod.h"
#include "progress.h"

HitboxManager gHitboxManager;

static void Hitbox_SweepBodies(void);
static void Hitbox_CheckOverlapAttackGuard(Hitbox* ah, Hitbox* dh);
static void Hitbox_CheckOverlapAttackHurt(Hitbox* ah, Hitbox* dh);
static void Hitbox_OnOverlapAttackGuard(Hitbox* ah, Hitbox* dh);
static void Hitbox_OnOverlapAttackHurt(Hitbox* ah, Hitbox* dh);

// atkにかけられる値(肉質,弱点属性)
static const s32 sDamageScale[9][4] = {
    {9, 9, 9, 9},
    {4, 4, 4, 4},
    {4, 3, 2, 6},
    {4, 6, 3, 2},
    {4, 2, 6, 3},
    {2, 2, 2, 2},
    {2, 1, 9, 3},
    {2, 3, 1, 9},
    {2, 9, 3, 1},
};

// 0x08007074
// Hitbox を 0 クリアする
static void UNUSED Hitbox_Clear(Hitbox* hitbox) {
  u32* p = (u32*)hitbox;
  p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
  return;
}

void Hitbox_ResetManager(void) {
  gHitboxManager.disabled = 0;
  gHitboxManager.sweep = 0;
  gHitboxManager.hitstop = 0;
  Hitbox_ClearAll();
}

// 030038e4 から 36バイト を0クリア
void Hitbox_ClearAll(void) {
  gHitboxManager.length = 0;
  MemFill32(0, &gHitboxManager.list[0][0], 36);
}

// 0x080070E0
void Hitbox_UpdateManager(void) {
  Hitbox_SweepBodies();
  if (gHitboxManager.hitstop != 0) {
    gHitboxManager.hitstop--;
    return;
  }

  gHitboxManager.talkTo = NULL;
  gHitboxManager.door = NULL;
  gHitboxManager.teleportal = NULL;
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_ALLY], gHitboxManager.list[HITBOX_GUARD][FACTION_ENEMY]);
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_ALLY], gHitboxManager.list[HITBOX_GUARD][FACTION_NEUTRAL]);
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_ENEMY], gHitboxManager.list[HITBOX_GUARD][FACTION_ALLY]);
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_ENEMY], gHitboxManager.list[HITBOX_GUARD][FACTION_NEUTRAL]);
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_NEUTRAL], gHitboxManager.list[HITBOX_GUARD][FACTION_ENEMY]);
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_NEUTRAL], gHitboxManager.list[HITBOX_GUARD][FACTION_ALLY]);
  Hitbox_CheckOverlapAttackGuard(gHitboxManager.list[HITBOX_ATTACK][FACTION_NEUTRAL], gHitboxManager.list[HITBOX_GUARD][FACTION_NEUTRAL]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_ALLY], gHitboxManager.list[HITBOX_HURT][FACTION_ENEMY]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_ALLY], gHitboxManager.list[HITBOX_HURT][FACTION_NEUTRAL]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_ENEMY], gHitboxManager.list[HITBOX_HURT][FACTION_ALLY]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_ENEMY], gHitboxManager.list[HITBOX_HURT][FACTION_NEUTRAL]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_NEUTRAL], gHitboxManager.list[HITBOX_HURT][FACTION_ENEMY]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_NEUTRAL], gHitboxManager.list[HITBOX_HURT][FACTION_ALLY]);
  Hitbox_CheckOverlapAttackHurt(gHitboxManager.list[HITBOX_ATTACK][FACTION_NEUTRAL], gHitboxManager.list[HITBOX_HURT][FACTION_NEUTRAL]);
}

void Hitbox_InitBody(HitboxBody* body, const HitboxDef* defs, Coords32* coord, s16 hp) {
  body->status = 0;
  body->prevStatus = 0;
  body->invincibleTime = 0;
  body->coord = coord;
  body->hp = hp;
  body->onHit = NULL;
  body->unk_28 = 0;
  body->owner = NULL;
  *(u32*)&body->invincibleTime = 0;

  Hitbox_SetDefs(body, defs);
}

void Hitbox_SetDefs(HitboxBody* body, const HitboxDef* defs) {
  body->hitboxDefs = defs;
  body->hardness = 0;
  body->overrideFlags = 0;
}

// 武器の当たり判定を設定し, 0 以上を渡した攻撃の値を HitboxDef の値の代わりに固定する
void Hitbox_InitWeaponBody(HitboxBody* body, const HitboxDef* defs, s16 damage, s16 element, s16 atkFlags, s16 comboLv) {
  u32 overrideFlags;

  body->hitboxDefs = defs;
  body->damage = damage;
  body->element = (u8)element;
  body->atkFlags = (u8)atkFlags;
  body->comboLv = (u8)comboLv;
  body->hardness = 0;

  overrideFlags = (damage >= 0);  // OVERRIDE_DAMAGE
  if (element >= 0) overrideFlags |= OVERRIDE_ELEMENT;
  if (atkFlags >= 0) overrideFlags |= OVERRIDE_ATK_FLAGS;
  if (comboLv >= 0) overrideFlags |= OVERRIDE_COMBO_LV;
  body->overrideFlags = (u8)overrideFlags;
}

static void UNUSED Hitbox_SetDefsWithHardness(HitboxBody* body, const HitboxDef* defs, u8 hardness) {
  body->hitboxDefs = defs;
  body->hardness = hardness;
  body->overrideFlags = 0;
}

// 0x0800729C
// 毎フレーム呼び出されて, body が持つ HitboxDef の配列を 1 つずつ gHitboxManager のリストに登録する
// 登録と一緒に, 無敵時間を 1 減らし, prevStatus に status を写して status を 0 に戻す (Hitbox_AddFlipable, Hitbox_AddRotatable も同じ)
void Hitbox_AddNonAffine(HitboxBody* body) {
  const HitboxDef* def = body->hitboxDefs;
  Coords32* c = body->coord;
  if ((body->invincibleTime & INVINCIBLE_TIME_MASK) != 0) {
    body->invincibleTime = (body->invincibleTime & INVINCIBLE_LOCKED) | ((body->invincibleTime & INVINCIBLE_TIME_MASK) - 1);
  }
  if (def == NULL) return;
  if ((def->damage == 0) && (def->hitzone == 0)) {
    body->prevStatus = body->status;
    body->status = 0;
    return;
  }
  while (TRUE) {
    u32 i;
    Hitbox* h;
    if (gHitboxManager.length >= 64) break;  // バッファが一杯なら残りは登録しない
    i = gHitboxManager.length;
    h = &gHitboxManager.buf[i];
    gHitboxManager.length = i + 1;

    h->body = body;
    h->data = def;
    (h->c).x = c->x + (def->range).x;
    (h->c).y = c->y + (def->range).y;
    h->w = (def->range).w, h->h = (def->range).h;

    h->next = gHitboxManager.list[def->kind][def->faction];
    gHitboxManager.list[def->kind][def->faction] = h;

    if (def->remaining == 0) break;
    def++;
  }
  body->prevStatus = body->status;
  body->status = 0;
}

// Hitbox_AddNonAffine と同じように登録するが, flip (bit0: X_FLIP, bit1: Y_FLIP) に応じて HitboxDef の位置を左右, 上下に反転する
void Hitbox_AddFlipable(HitboxBody* body, u8 flip) {
  const HitboxDef* def = body->hitboxDefs;
  Coords32* c = body->coord;
  if ((body->invincibleTime & INVINCIBLE_TIME_MASK) != 0) {
    body->invincibleTime = (body->invincibleTime & INVINCIBLE_LOCKED) | ((body->invincibleTime & INVINCIBLE_TIME_MASK) - 1);
  }
  if (def == NULL) return;
  if ((def->damage == 0) && (def->hitzone == 0)) {
    body->prevStatus = body->status;
    body->status = 0;
    return;
  }
  while (TRUE) {
    u32 i;
    Hitbox* h;
    if (gHitboxManager.length >= 64) break;
    i = gHitboxManager.length;
    h = &gHitboxManager.buf[i];
    gHitboxManager.length = i + 1;

    h->body = body;
    h->data = def;
    if (flip & (X_FLIP >> 4)) {
      (h->c).x = c->x - (def->range).x;
    } else {
      (h->c).x = c->x + (def->range).x;
    }
    if (flip & (Y_FLIP >> 4)) {
      (h->c).y = c->y - (def->range).y;
    } else {
      (h->c).y = c->y + (def->range).y;
    }
    h->w = (def->range).w, h->h = (def->range).h;

    h->next = gHitboxManager.list[def->kind][def->faction];
    gHitboxManager.list[def->kind][def->faction] = h;

    if (def->remaining == 0) break;
    def++;
  }
  body->prevStatus = body->status;
  body->status = 0;
}

// Hitbox_AddFlipable と同じように登録するが, 反転の前に HitboxDef の位置を angle だけ回転させる
void Hitbox_AddRotatable(HitboxBody* body, u8 flip, u8 angle) {
  const HitboxDef* def = body->hitboxDefs;
  Coords32* c = body->coord;
  s32 sin = SIN(0xFF - angle);
  s32 cos = COS(0xFF - angle);
  if ((body->invincibleTime & INVINCIBLE_TIME_MASK) != 0) {
    body->invincibleTime = (body->invincibleTime & INVINCIBLE_LOCKED) | ((body->invincibleTime & INVINCIBLE_TIME_MASK) - 1);
  }
  if (def == NULL) return;
  if ((def->damage == 0) && (def->hitzone == 0)) {
    body->prevStatus = body->status;
    body->status = 0;
    return;
  }
  while (TRUE) {
    u32 i;
    Hitbox* h;
    s32 x, y;
    if (gHitboxManager.length >= 64) break;
    i = gHitboxManager.length;
    h = &gHitboxManager.buf[i];
    gHitboxManager.length = i + 1;

    h->body = body;
    h->data = def;
    x = Q8_MUL_FLOOR(cos, (def->range).x) + Q8_MUL_FLOOR(sin, (def->range).y);
    y = Q8_MUL_FLOOR(cos, (def->range).y) - Q8_MUL_FLOOR(sin, (def->range).x);
    if (flip & (X_FLIP >> 4)) {
      (h->c).x = c->x - x;
    } else {
      (h->c).x = c->x + x;
    }
    if (flip & (Y_FLIP >> 4)) {
      (h->c).y = c->y - y;
    } else {
      (h->c).y = c->y + y;
    }
    h->w = (def->range).w, h->h = (def->range).h;

    h->next = gHitboxManager.list[def->kind][def->faction];
    gHitboxManager.list[def->kind][def->faction] = h;

    if (def->remaining == 0) break;
    def++;
  }
  body->prevStatus = body->status;
  body->status = 0;
}

/**
 * @brief 攻撃側が食らう側に与えるダメージ量を計算する
 * @param a 攻撃側の HitboxBody
 * @param d 食らう側の HitboxBody
 * @return 与えるダメージ (ダメージが通らないなら 0, 通るなら最低 1)
 */
s32 Hitbox_CalcDamage(HitboxBody* a, HitboxBody* d) {
  const HitboxDef* def = d->hitDef;
  const u8 hardness = def->hardness | d->hardness;
  s32 damage;

  if (gHitboxManager.disabled & HITBOXMAN_DISABLED) return 0;
  if (def->hitzone == 0xFF) return 0;
  if (hardness & NO_DAMAGE) return 0;
  if (sDamageScale[def->hitzone][a->element] == 9) return 0;

  damage = (a->damage * sDamageScale[def->hitzone][a->element]) >> 2;
  if (def->role == ROLE_PLAYER) {
    if (FLAG(gRunProgress.progress.flags, PUTITE_ENABLED) && (a->damage == 254)) damage = 8;
    if (FLAG(gSystemSaveData.flags, MOD_DAMAGE_50P)) damage >>= 1;
  }
  if (hardness & HARDNESS_WEAK) damage <<= 1;
  if (hardness & LITTLE_HARD) damage = (damage << 1) / 3;
  if (damage != 0) return damage;
  return 1;
}

// 攻撃判定と喰らい判定が重なったときの結果 (会話やドアの判定, 拘束, ダメージ, 無敵時間) を両者の HitboxBody に反映する
void Hitbox_ResolveAttackHurt(HitboxBody* a, HitboxBody* d) {
  if (gHitboxManager.disabled & HITBOXMAN_DISABLED) return;
  if ((a->atkLayer & (d->hitDef)->attr.hurtMask) == 0) return;

  // 会話, ドア, テレポータルの判定に入った
  if ((a->hitDef)->role == ROLE_CHAT) {
    a->status |= BODY_STATUS_CHAT;
    d->status |= BODY_STATUS_CHAT;
    gHitboxManager.talkTo = a;
  }
  if ((a->hitDef)->role == ROLE_DOOR_3D) {
    a->status |= BODY_STATUS_DOOR;
    d->status |= BODY_STATUS_DOOR;
    gHitboxManager.door = a;
  }
  if ((a->hitDef)->role == ROLE_TELEPORTAL) {
    a->status |= BODY_STATUS_TELEPORTAL;
    d->status |= BODY_STATUS_TELEPORTAL;
    gHitboxManager.teleportal = a;
  }

  if ((gHitboxManager.disabled >> (d->hitDef)->faction) & 1) return;

  // 拘束技
  if (((a->hitDef)->bindFlags & (BIND_UNK5 | BIND_CAN_BIND)) && ((d->hitDef)->bindFlags & BIND_BINDABLE)) {
    if (!(a->status & BODY_STATUS_BINDING) && !(d->status & BODY_STATUS_BOUND)) {
      if ((a->prevStatus & BODY_STATUS_BINDING) || (d->prevStatus & BODY_STATUS_BOUND)) {
        // 前のフレームから拘束が続いている, 振りほどかれるまで続ける
        if ((a->bindPair == d) && (d->bindPair == a)) {
          if ((((a->hitDef)->bindFlags & BIND_KEEP) && (a->bindStrength != 0)) || (a->bindStrength != 0 && d->bindStrength != 0)) {
            a->hitStatus |= BODY_STATUS_BINDING;
            d->hitStatus |= BODY_STATUS_BOUND;
            a->status |= a->hitStatus;
            d->status |= d->hitStatus;
          }
        }
      } else {
        // 新しく拘束する
        a->bindPair = d;
        d->bindPair = a;
        a->bindStrength = d->bindStrength = ((a->hitDef)->bindFlags & BIND_PARAM_MASK) >> 1;
        a->hitStatus |= BODY_STATUS_BINDING;
        d->hitStatus |= BODY_STATUS_BOUND;
        a->status |= a->hitStatus;
        d->status |= d->hitStatus;
      }
    }
  }

  // このフレームですでに当たっている
  if (d->status & (BODY_STATUS_WHITE | BODY_STATUS_HIT_NO_DAMAGE)) return;

  if (a->atkLayer & (d->hitDef)->layer.noDamage) {
    // ダメージのない当たり (トグルスイッチの切り替えなど)
    if (((a->hitDef)->role == ROLE_PLAYER) && ((a->hitDef)->attr.atk.type != ATK_NORMAL) && (d->prevStatus & (BODY_STATUS_HIT_NO_DAMAGE | BODY_STATUS_HIT_NO_DAMAGE_REPEAT)) && (d->hitAtkType == (a->hitDef)->attr.atk.type) && (d->invincibleLv >= a->comboLv)) {
      // プレイヤーの同じ攻撃が重なり続けている
      a->opponent = d;
      d->opponent = a;
      d->status |= BODY_STATUS_HIT_NO_DAMAGE_REPEAT;
      return;
    }
    if ((d->hitDef)->hitzone != 0xFF) {
      a->opponent = d;
      a->hitStatus |= BODY_STATUS_DEALT_NO_DAMAGE;
      if ((d->hitDef)->hardness & METAL) a->hitStatus |= BODY_STATUS_BLOCKED;
    }
    if ((d->invincibleTime != 0) || (a->damage == 0xFF)) {
      a->status |= a->hitStatus;
      return;
    }
    d->opponent = a;
    d->hitStatus |= BODY_STATUS_HIT_NO_DAMAGE;
    d->hitAtkType = (a->hitDef)->attr.atk.type;
    d->hitElement = a->element;
    d->invincibleLv = a->comboLv;
    if (a->atkFlags & ATKFLAG_BLOCK) d->hitStatus |= BODY_STATUS_BLOCKED;
    if (a->atkFlags & ATKFLAG_B0) d->hitStatus |= BODY_STATUS_B14;
    if (a->atkFlags & ATKFLAG_ENCHANTABLE) d->hitStatus |= BODY_STATUS_HIT_BY_ENCHANTABLE;
    if (a->atkFlags & ATKFLAG_SLASH) d->hitStatus |= BODY_STATUS_SLASHED;
    if (a->atkFlags & ATKFLAG_RECOIL) d->hitStatus |= BODY_STATUS_RECOILED;
    if (a->atkFlags & ATKFLAG_CANCEL) d->hitStatus |= BODY_STATUS_CANCELED;
    if (((d->hitDef)->hitzone != 0xFF) && (((a->hitDef)->attr.atk.type == ATK_SABER) || ((a->hitDef)->attr.atk.type == ATK_ROD))) gHitboxManager.hitstop = 4;
    a->status |= a->hitStatus;
    d->status |= d->hitStatus;
    return;
  }

  // ダメージのある当たり
  if (((a->hitDef)->role == ROLE_PLAYER) && ((a->hitDef)->attr.atk.type != ATK_NORMAL) && (d->prevStatus & (BODY_STATUS_WHITE | BODY_STATUS_DAMAGED_REPEAT)) && (d->hitAtkType == (a->hitDef)->attr.atk.type) && (d->invincibleLv >= a->comboLv)) {
    // プレイヤーの同じ攻撃が重なり続けている, ダメージは与えない
    a->opponent = d;
    d->opponent = a;
    d->status |= BODY_STATUS_DAMAGED_REPEAT;
    return;
  }
  if ((d->hitDef)->hitzone != 0xFF) {
    a->opponent = d;
    a->hitStatus |= BODY_STATUS_HIT;
    if ((d->hitDef)->hardness & METAL) {
      d->hitStatus |= BODY_STATUS_BLOCKING;
      a->hitStatus |= BODY_STATUS_BLOCKED;
    }
  }

  // 無敵中のボスには, 無敵レベルを超える連鎖値の攻撃しか当たらない
  if (((d->hitDef)->role == ROLE_BOSS) && (d->invincibleTime != 0) && (d->invincibleLv >= a->comboLv) && ((a->hitDef)->attr.atk.type != ATK_NORMAL)) {
    a->hitStatus = 0;
    return;
  }

  if (((d->invincibleTime != 0) && (d->invincibleLv >= a->comboLv)) || (a->damage == 0xFF)) {
    // 無敵中でダメージが通らない
    if (a->atkFlags & ATKFLAG_BLOCK) {
      a->opponent = d;
      d->status |= BODY_STATUS_BLOCKED;
      a->hitStatus |= BODY_STATUS_BLOCKING;
    }
    if (a->atkFlags & ATKFLAG_CANCEL) {
      a->opponent = d;
      d->status |= BODY_STATUS_CANCELED;
      a->hitStatus |= BODY_STATUS_CANCELING;
    }
    a->status |= a->hitStatus;
    return;
  }

  // ダメージが通った
  d->opponent = a;
  d->hitStatus |= BODY_STATUS_WHITE;
  d->hitAtkType = (a->hitDef)->attr.atk.type;
  d->hitElement = a->element;
  d->invincibleLv = a->comboLv;
  if (a->atkFlags & ATKFLAG_BLOCK) {
    a->hitStatus |= BODY_STATUS_BLOCKING;
    d->hitStatus |= BODY_STATUS_BLOCKED;
  }
  if (a->atkFlags & ATKFLAG_B0) d->hitStatus |= BODY_STATUS_B14;
  if (a->atkFlags & ATKFLAG_ENCHANTABLE) d->hitStatus |= BODY_STATUS_HIT_BY_ENCHANTABLE;
  if (a->atkFlags & ATKFLAG_SLASH) d->hitStatus |= BODY_STATUS_SLASHED;
  if (a->atkFlags & ATKFLAG_RECOIL) d->hitStatus |= BODY_STATUS_RECOILED;
  if (a->atkFlags & ATKFLAG_CANCEL) {
    a->hitStatus |= BODY_STATUS_CANCELING;
    d->hitStatus |= BODY_STATUS_CANCELED;
  }

  d->hp -= Hitbox_CalcDamage(a, d);
  if (d->hp <= 0) {
    d->hp = 0;
    d->hitStatus |= BODY_STATUS_DEAD;
  }
  if (((d->hitDef)->hitzone != 0xFF) && (((a->hitDef)->attr.atk.type == ATK_SABER) || ((a->hitDef)->attr.atk.type == ATK_ROD))) gHitboxManager.hitstop = 4;

  // プレイヤーとボスは食らったあと 90 フレーム無敵になる
  if ((d->hitDef)->role == ROLE_PLAYER) {
    d->invincibleTime = 90;
  } else if ((d->hitDef)->role == ROLE_BOSS) {
    d->invincibleTime = 90;
  }
  a->status |= a->hitStatus;
  d->status |= d->hitStatus;
}

static bool8 UNUSED Hitbox_DealOneDamage(HitboxBody* a, HitboxBody* d) {
  const u8 hardness = (d->hitDef)->hardness | d->hardness;
  if (gHitboxManager.disabled & HITBOXMAN_DISABLED) return FALSE;
  if (!(hardness & NO_DAMAGE)) {
    d->hp--;
    d->opponent = a;
    d->status |= BODY_STATUS_WHITE;
    d->hitAtkType = (a->hitDef)->attr.atk.type;
    d->hitElement = a->element;
    d->invincibleLv = a->comboLv;
    if (d->hp < 1) {
      d->hp = 0;
      d->status |= BODY_STATUS_DEAD;
    }
    switch ((d->hitDef)->role) {
      case ROLE_PLAYER: {
        d->invincibleTime = 90;
        break;
      }
      case ROLE_BOSS: {
        d->invincibleTime = 90;
        break;
      }
    }
  }
  return TRUE;
}

u16 Hitbox_ApplySpikeDamage(HitboxBody* body, u8 damage) {
  const u8 hardness = (body->hitDef)->hardness | body->hardness;
  if (gHitboxManager.disabled & HITBOXMAN_DISABLED) return 0;
  if (body->invincibleTime != 0) return 0;

  if (hardness & HARDNESS_WEAK) damage *= 2;
  if (hardness & LITTLE_HARD) damage = (damage * 2) / 3;
  if (damage == 0) damage = 1;

  if (!(hardness & NO_DAMAGE)) {
    body->hp -= damage;
    if (body->hp < 1) {
      body->hp = 0;
      body->hitStatus |= BODY_STATUS_DEAD;
    }

    switch (body->hitDef->role) {
      case ROLE_PLAYER: {
        body->invincibleTime = 90;
        break;
      }
      case ROLE_BOSS: {
        body->invincibleTime = 90;
        break;
      }
    }
  }
  return damage;
}

/*
    毎フレーム呼び出される
      .sweepフラグが立っていたら、フラグの種類に応じて対象のHitboxBodyを全部殺す
 */
static void Hitbox_SweepBodies(void) {
  s32 faction;
  for (faction = 0; faction < 3; faction++) {
    if ((gHitboxManager.sweep >> faction) & 1) {
      Hitbox* hitbox = gHitboxManager.list[HITBOX_HURT][faction];
      for (; hitbox != NULL; hitbox = hitbox->next) {
        HitboxBody* body;
        (hitbox->body)->hitElement = 0;

        if (hitbox->body->hp != 0) {
          hitbox->body->hp = 0;
          (hitbox->body)->status |= (BODY_STATUS_WHITE | BODY_STATUS_DEAD);
        } else {
          (hitbox->body)->status |= BODY_STATUS_DEAD;
        }
      }
    }
  }
}

/**
 * @brief 攻撃判定とガード判定のリストを総当たりで調べ, Hitboxが重なっていたら Hitbox_OnOverlapAttackGuard を呼び出す
 * @param attack 攻撃判定 (HITBOX_ATTACK) のリスト
 * @param guard ガード判定 (HITBOX_GUARD) のリスト
 * @note 0x08007D38
 */
static void Hitbox_CheckOverlapAttackGuard(Hitbox* a, Hitbox* guard) {
  if ((a != NULL) && (guard != NULL)) {
    while (a != NULL) {
      s32 x = (a->c).x;
      s32 y = (a->c).y;
      u16 aw = a->w;
      u16 ah = a->h;

      Hitbox* d = guard;
      while (d != NULL) {
        if (a->body != d->body) {
          u32 w = aw + d->w;
          u32 h = ah + d->h;
          s32 dx = x - (d->c).x;
          if (dx + (w >> 1) < w) {  // dx >= -w/2 && dx < w/2
            s32 dy = y - (d->c).y;
            if (dy + (h >> 1) < h) {  // dy >= -h/2 && dy < h/2
              Hitbox_OnOverlapAttackGuard(a, d);
            }
          }
        }
        d = d->next;
      }
      a = a->next;
    }
  }
}

/**
 * @brief 攻撃判定と喰らい判定のリストを総当たりで調べ, Hitboxが重なっていたら Hitbox_OnOverlapAttackHurt を呼び出す
 * @details 呼び出す関数が Hitbox_OnOverlapAttackHurt に変わった以外は, Hitbox_CheckOverlapAttackGuard と全く同じ
 * @param attack 攻撃判定 (HITBOX_ATTACK) のリスト
 * @param hurt 喰らい判定 (HITBOX_HURT) のリスト
 * @note 0x08007DB0
 */
static void Hitbox_CheckOverlapAttackHurt(Hitbox* a, Hitbox* hurt) {
  if ((a != NULL) && (hurt != NULL)) {
    while (a != NULL) {
      s32 x = (a->c).x;
      s32 y = (a->c).y;
      u16 aw = a->w;
      u16 ah = a->h;

      Hitbox* d = hurt;
      while (d != NULL) {
        if (a->body != d->body) {
          u32 w = aw + d->w;
          u32 h = ah + d->h;
          s32 dx = x - (d->c).x;
          if (dx + (w >> 1) < w) {  // dx >= -w/2 && dx < w/2
            s32 dy = y - (d->c).y;
            if (dy + (h >> 1) < h) {  // dy >= -h/2 && dy < h/2
              Hitbox_OnOverlapAttackHurt(a, d);
            }
          }
        }
        d = d->next;
      }
      a = a->next;
    }
  }
}

/**
 * @brief 攻撃判定とガード判定が重なったときに, 両者に当たりのフラグを立て, 両者の onHit を呼び出す
 * @details 攻撃側の reachX をガード判定の手前までに狭め, ガードの向こう側の喰らい判定に当たらないようにする,
 *          ATKFLAG_IGNORE_GUARD の攻撃と ROLE_DOOR_3D の判定は何もしない
 * @param ah 攻撃判定 (HITBOX_ATTACK) の Hitbox
 * @param dh ガード判定 (HITBOX_GUARD) の Hitbox
 * @note 0x08007E28
 */
static void Hitbox_OnOverlapAttackGuard(Hitbox* ah, Hitbox* dh) {
  HitboxBody* a = ah->body;
  HitboxBody* d = dh->body;

  if (gHitboxManager.disabled & HITBOXMAN_DISABLED) return;
  if (ah->data->role == ROLE_DOOR_3D) return;

  if (!(a->overrideFlags & OVERRIDE_ATK_FLAGS)) a->atkFlags = ah->data->attr.atk.flags;
  if (a->atkFlags & ATKFLAG_IGNORE_GUARD) return;

  a->hitStatus = 0, d->hitStatus = 0;
  a->hitDef = ah->data;
  d->hitDef = dh->data;

  if (!(a->overrideFlags & OVERRIDE_ATK_FLAGS)) a->atkFlags = ah->data->attr.atk.flags;

  // ガードの向こう側の喰らい判定に当たらないよう, 攻撃の届く範囲を狭める
  if (!(a->status & BODY_STATUS_HIT_GUARD)) {
    a->reachX[0] = -0x8000;
    a->reachX[1] = 0x7FFF;
  }
  if (a->coord->x < d->coord->x) {
    a->reachX[1] = ((dh->c.x - dh->w) - a->coord->x) >> 8;
  } else {
    a->reachX[0] = ((dh->c.x + dh->w) - a->coord->x) >> 8;
  }

  if ((a->hitDef->role == ROLE_PLAYER) && (a->hitDef->attr.atk.type != ATK_NORMAL) && (d->prevStatus & (BODY_STATUS_GUARDED | BODY_STATUS_GUARDED_REPEAT))) {
    d->opponent = a;
    d->status |= BODY_STATUS_GUARDED_REPEAT;
  } else {
    if (d->hitDef->hardness & METAL) d->hitStatus |= BODY_STATUS_BLOCKING;
    d->opponent = a;
    d->hitStatus |= BODY_STATUS_GUARDED;
    if ((a->hitDef->attr.atk.type == ATK_SABER) || (a->hitDef->attr.atk.type == ATK_ROD)) gHitboxManager.hitstop = 4;
    if (d->hitDef->hardness & METAL) a->hitStatus |= BODY_STATUS_BLOCKED;
  }

  a->opponent = d;
  a->hitStatus |= BODY_STATUS_DEALT_NO_DAMAGE;
  a->hitStatus |= BODY_STATUS_HIT_GUARD;
  if (a->atkFlags & ATKFLAG_RECOIL) d->hitStatus |= BODY_STATUS_GUARD_RECOILED;
  a->status |= a->hitStatus;
  d->status |= d->hitStatus;

  if ((a->onHit == NULL) && (d->onHit == NULL)) return;
  if ((a->hitStatus == 0) && (d->hitStatus == 0)) return;

  {
    Coords32 dir;  // 食らう側から攻撃側への向き
    Coords32 pos;  // 当たった位置
    u16 distance;

    dir.x = ah->c.x - dh->c.x;
    dir.y = ah->c.y - dh->c.y;
    pos.x = dh->c.x + (dir.x * dh->w) / (ah->w + dh->w);
    pos.y = dh->c.y + (dir.y * dh->h) / (ah->h + dh->h);
    distance = Sqrt(POW2(dir.x) + POW2(dir.y));
    dir.x = (dir.x << 8) / distance;
    dir.y = (dir.y << 8) / distance;

    if ((a->onHit != NULL) && (a->hitStatus != 0)) {
      (a->onHit)(a, &pos, &dir);
    }
    if ((d->onHit != NULL) && (d->hitStatus != 0)) {
      dir.x = -dir.x;
      dir.y = -dir.y;
      (d->onHit)(d, &pos, &dir);
    }
  }
}

/**
 * @brief 攻撃判定と喰らい判定が重なったときに, 攻撃側の値をそろえて当たりを解決し, 両者の onHit を呼び出す
 * @details 攻撃側の damage, element, atkFlags, comboLv, atkLayer を, 固定されていなければ HitboxDef の値で上書きしてから Hitbox_ResolveAttackHurt を呼ぶ,
 *          onHit には当たった位置と, 食らう側から攻撃側への向き (長さ 0x100) を渡す (食らう側には向きを反転して渡す)
 * @param ah 攻撃判定 (HITBOX_ATTACK) の Hitbox
 * @param dh 喰らい判定 (HITBOX_HURT) の Hitbox
 */
static void Hitbox_OnOverlapAttackHurt(Hitbox* ah, Hitbox* dh) {
  HitboxBody* a = ah->body;
  HitboxBody* d = dh->body;

  if (a->status & BODY_STATUS_HIT_GUARD) {
    if ((dh->c.x - dh->w) > a->coord->x + PIXEL(a->reachX[1])) return;
    if ((dh->c.x + dh->w) < a->coord->x + PIXEL(a->reachX[0])) return;
  }

  a->hitStatus = 0, d->hitStatus = 0;
  a->hitDef = ah->data;
  d->hitDef = dh->data;

  if (!(a->overrideFlags & OVERRIDE_DAMAGE)) a->damage = ah->data->damage;
  if (!(a->overrideFlags & OVERRIDE_ELEMENT)) a->element = ah->data->attr.atk.element;
  if (!(a->overrideFlags & OVERRIDE_ATK_FLAGS)) a->atkFlags = ah->data->attr.atk.flags;
  if (!(a->overrideFlags & OVERRIDE_COMBO_LV)) a->comboLv = ah->data->attr.atk.comboLv;

  if (!(a->overrideFlags & OVERRIDE_LAYER)) {
    a->atkLayer = ah->data->layer.atk;
  } else {
    // 攻撃のレイヤーを, 攻撃タイプと属性から作り直す
    AtkLayer layer;
    if (ah->data->attr.atk.type < 4) {
      if (!(a->atkFlags & ATKFLAG_B0)) {
        s32 base = ATK_LAYER_BASE(ah->data->attr.atk.type);
        u8 element = a->element;
        if (a->atkFlags & ATKFLAG_ENCHANTABLE) {
          s32 shift = element + 1;  // ATK_LAYER_ENCHANTABLE と同じく 1 つ隣のビットを使う
          layer = 1 << (base + shift);
        } else {
          layer = 1 << (base + element);  // ATK_LAYER と同じ
        }
      } else {
        layer = ATK_LAYER_B0;
      }
    } else {
      // タイプ 4 以降は攻撃タイプごとに決まったビットを使う (属性で変わるものもある)
      layer = (ah->data->attr.atk.type == ATK_LASER_SHOT)      ? ATK_LAYER_LASER_SHOT
              : (ah->data->attr.atk.type < 8)                  ? (1 << (ah->data->attr.atk.type - 3))  // ATK_LAYER_UNK5, ATK_LAYER_BURST_SHOT, ATK_LAYER_BLIZZARD_ARROW
              : (ah->data->attr.atk.type < 12)                 ? ((a->element != ELEMENT_NONE) ? ATK_LAYER_UNK8_11(a->element) : ATK_LAYER_UNK8_11(ELEMENT_NONE))
              : (ah->data->attr.atk.type == ATK_UNK12)         ? ATK_LAYER_UNK12
              : (ah->data->attr.atk.type == ATK_SOUL_LAUNCHER) ? ((a->element == ELEMENT_FLAME) ? ATK_LAYER_SOUL_LAUNCHER_FLAME : ATK_LAYER_SOUL_LAUNCHER)
              : (ah->data->attr.atk.type == ATK_UNK14)         ? ((a->element == ELEMENT_THUNDER) ? ATK_LAYER_UNK14_THUNDER : ATK_LAYER_LASER_SHOT)
                                                               : ((a->element == ELEMENT_ICE) ? ATK_LAYER_UNK15_ICE : ATK_LAYER_LASER_SHOT);
    }
    a->atkLayer = layer;
  }

  Hitbox_ResolveAttackHurt(a, d);
  if ((a->onHit == NULL) && (d->onHit == NULL)) return;
  if ((a->hitStatus == 0) && (d->hitStatus == 0)) return;

  {
    Coords32 dir;  // 食らう側から攻撃側への向き
    Coords32 pos;  // 当たった位置
    u16 distance;

    dir.x = ah->c.x - dh->c.x;
    dir.y = ah->c.y - dh->c.y;
    pos.x = dh->c.x + (dir.x * dh->w) / (ah->w + dh->w);
    pos.y = dh->c.y + (dir.y * dh->h) / (ah->h + dh->h);
    distance = Sqrt(POW2(dir.x) + POW2(dir.y));
    dir.x = (dir.x << 8) / distance;
    dir.y = (dir.y << 8) / distance;

    if ((a->onHit != NULL) && (a->hitStatus != 0)) {
      (a->onHit)(a, &pos, &dir);
    }
    if ((d->onHit != NULL) && (d->hitStatus != 0)) {
      dir.x = -dir.x;
      dir.y = -dir.y;
      (d->onHit)(d, &pos, &dir);
    }
  }
}
