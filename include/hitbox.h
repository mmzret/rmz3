#ifndef __INCLUDE_HITBOX_H__
#define __INCLUDE_HITBOX_H__

#include "gba/gba.h"
#include "types.h"

#define SWEEP_ALL_ENEMY (1 << 1)

// HitboxDef.role, この当たり判定が果たす役割
enum HitboxRole {
  ROLE_NONE = 0,        // 普通の当たり判定
  ROLE_PLAYER = 1,      // プレイヤー (ゼロ) 側の判定, 喰らい判定ならダメージ50%の設定やプチットが効き, 被弾後に90フレームの無敵時間
  ROLE_BOSS = 2,        // ボスの判定, 被弾後に90フレームの無敵時間, 無敵中は invincibleLv を超える攻撃だけが通る
  ROLE_CHAT = 3,        // 会話の接触判定
  ROLE_DOOR_3D = 4,     // 奥へ進むドアの判定
  ROLE_TELEPORTAL = 5,  // テレポータルの判定
};

// HitboxBody.overrideFlags
#define OVERRIDE_DAMAGE (1 << 0)                                // HitboxBody.damage
#define OVERRIDE_ELEMENT (1 << 1)                               // HitboxBody.element
#define OVERRIDE_ATK_FLAGS (1 << 2)                             // HitboxBody.atkFlags
#define OVERRIDE_COMBO_LV (1 << 3)                              // HitboxBody.comboLv
#define OVERRIDE_LAYER (OVERRIDE_ELEMENT | OVERRIDE_ATK_FLAGS)  // 属性か性質を固定しているときは, atkLayer を HitboxDef.layer.atk からコピーせず attr.atk.type と element から作り直す

// HitboxDef.hardness
#define METAL (1 << 0)  // 攻撃が当たった時に金属音がなり、バスターが貫通しなくなる(ダメージは通る)
#define NO_DAMAGE (1 << 1)
#define LITTLE_HARD (1 << 2)  // Take 2/3 damage
#define HARDNESS_B3 (1 << 3)
#define HARDNESS_WEAK (1 << 4)  // Take 2x damage

// HitboxDef.bindFlags, 束縛 (Binding) のフラグ
enum BindFlags {
  BIND_CAN_BIND = (1 << 0),  // 攻撃側がこれを持つと束縛を仕掛けられる
  BIND_KEEP = (1 << 1),      // 攻撃側がこれを持つと, 受けた側が連打で振りほどいても (受けた側の bindStrength が 0 になっても) 束縛が続く
  BIND_BINDABLE = (1 << 2),  // 受ける側がこれを持つと束縛される
  BIND_UNK5 = (1 << 5),      // 攻撃側がこれを持つと BIND_CAN_BIND と同じく束縛を仕掛けられる, BIND_PARAM_MASK の中のビット
  BIND_PARAM_MASK = 0xF0,    // (bindFlags & BIND_PARAM_MASK) >> 1 が両者の HitboxBody.bindStrength に入る, データでは 0x20 か 0x40
};

// HitboxManager.disabled
#define HITBOXMAN_DISABLED (1 << 7)

// HitboxDef.attr.atk.type
enum HitboxAtkType {
  ATK_NORMAL = 0,            // 通常攻撃
  ATK_SABER = 1,             // 特殊攻撃, 4フレームのヒットストップが発生する
  ATK_ROD = 2,               // リコイルロッド, 4フレームのヒットストップが発生する
  ATK_SHIELD_BOOMERANG = 3,  // 投げたシールドブーメラン (shield_fly.c)
  ATK_LASER_SHOT = 4,        // バスターのリフレクトレーザー
  ATK_UNK5 = 5,
  ATK_BURST_SHOT = 6,      // バスターのバーストショット
  ATK_BLIZZARD_ARROW = 7,  // バスターのブリザードアロー
  ATK_UNK8 = 8,
  ATK_UNK9 = 9,
  ATK_UNK10 = 10,
  ATK_THROW_BLADE = 11,  // ザンエイダン (投げたセイバー)
  ATK_UNK12 = 12,
  ATK_SOUL_LAUNCHER = 13,
  ATK_UNK14 = 14,
  ATK_UNK15 = 15,
  ATK_NONE = 0xFF,  // コードでは未使用
};

// HitboxDef.kind
enum HitboxKind {
  HITBOX_ATTACK = 0,  // 攻撃判定
  HITBOX_HURT = 1,    // 喰らい判定, 攻撃判定と重なるとダメージを受ける
  HITBOX_GUARD = 2,   // ガード判定, 攻撃判定と重なってもダメージを受けず, hardness が METAL なら攻撃側を弾く (シールドブーメランやランプロートの盾など)
};

// Hitbox どうしの判定は, 異なる faction の間でだけ起きる
enum HitboxFaction {
  FACTION_ALLY = 0,     // 味方側の攻撃
  FACTION_ENEMY = 1,    // 敵側の攻撃(=ゼロにダメージがあるもの)
  FACTION_NEUTRAL = 2,  // NPC(敵ではないけど会話のために接触判定はしたい) や 中立(兵器再生工場のハンマー振り子やリコイルロッドで吹き飛ばした敵)
};

// HitboxBody.status, HitboxBody.hitStatus
typedef u32 BodyStatus;                            // BODY_STATUS_* (e.g. BODY_STATUS_WHITE)
#define BODY_STATUS_WHITE (1 << 0)                 // 0x1, 真っ白にする 被ダメの無敵エフェクト用
#define BODY_STATUS_DAMAGED_REPEAT (1 << 1)        // 0x2, 受けた側: ROLE_PLAYER の攻撃が同じ種類のまま続けて重なった (前のフレームに WHITE かこれが立っていて, 連鎖値が invincibleLv 以下なら), ダメージは与えない
#define BODY_STATUS_HIT (1 << 2)                   // 0x4, 攻撃側: 喰らい判定に当たった (武器が命中を数えるのに使う)
#define BODY_STATUS_HIT_NO_DAMAGE (1 << 3)         // 0x8, 受ける側: layer.noDamage に一致する攻撃を受けた, ダメージはない (トグルスイッチの切り替えなど)
#define BODY_STATUS_HIT_NO_DAMAGE_REPEAT (1 << 4)  // 0x10, DAMAGED_REPEAT の HIT_NO_DAMAGE 版
#define BODY_STATUS_DEALT_NO_DAMAGE (1 << 5)       // 0x20, 攻撃側: 当たったがダメージを与えなかった (layer.noDamage の相手かガード判定に当たった)
#define BODY_STATUS_GUARDED (1 << 6)               // 0x40, ガード側: ガード判定が攻撃を受けた
#define BODY_STATUS_GUARDED_REPEAT (1 << 7)        // 0x80, DAMAGED_REPEAT の GUARDED 版
#define BODY_STATUS_HIT_GUARD (1 << 8)             // 0x100, 攻撃側: ガード判定に当たった, 以後 reachX の外の喰らい判定には当たらない
#define BODY_STATUS_DEAD (1 << 9)                  // 0x200, ボディのHPが0になるとセット、ゼロのときにこのフラグを立てるとミッション失敗になるのでおそらく死亡判定
#define BODY_STATUS_BOUND (1 << 10)                // 0x400, 束縛されている側
#define BODY_STATUS_BINDING (1 << 11)              // 0x800, 束縛している側
#define BODY_STATUS_BLOCKED (1 << 12)              // 0x1000, 硬いものにあたって無効化されたか
#define BODY_STATUS_BLOCKING (1 << 13)             // 0x2000, 攻撃を弾いた側 (弾かれた側には BLOCKED が立つ)
#define BODY_STATUS_B14 (1 << 14)                  // 0x4000
#define BODY_STATUS_HIT_BY_ENCHANTABLE (1 << 15)   // 0x8000, 受けた側: 攻撃側が ATKFLAG_ENCHANTABLE を持っていた
#define BODY_STATUS_SLASHED (1 << 16)              // 0x10000, 死亡時の切断演出の有無？
#define BODY_STATUS_RECOILED (1 << 17)             // 0x20000, Pushed by recoil rod
#define BODY_STATUS_GUARD_RECOILED (1 << 18)       // 0x40000, ガード側: ATKFLAG_RECOIL の攻撃がガード判定に当たった (RECOILED のガード版)
#define BODY_STATUS_B19 (1 << 19)                  // 0x80000, 不使用?
#define BODY_STATUS_B20 (1 << 20)                  // 0x100000, 不使用?
#define BODY_STATUS_B21 (1 << 21)                  // 0x200000, 不使用?
#define BODY_STATUS_CANCELED (1 << 22)             // 0x400000, ATKFLAG_CANCEL の攻撃を受けた側 (レモンなどの弾はこれで消える)
#define BODY_STATUS_CANCELING (1 << 23)            // 0x800000, CANCELED のときの攻撃側
#define BODY_STATUS_B24 (1 << 24)                  // 0x1000000, 不使用?
#define BODY_STATUS_B25 (1 << 25)                  // 0x2000000, 不使用?
#define BODY_STATUS_B26 (1 << 26)                  // 0x4000000, 不使用?
#define BODY_STATUS_B27 (1 << 27)                  // 0x8000000, 不使用?
#define BODY_STATUS_B28 (1 << 28)                  // 0x10000000, 不使用?
#define BODY_STATUS_CHAT (1 << 29)                 // 0x20000000, 上ボタンで会話ができるときに立つ
#define BODY_STATUS_DOOR (1 << 30)                 // 0x40000000, 上ボタンでドアに入れるときに立つ
#define BODY_STATUS_TELEPORTAL (1 << 31)           // 0x80000000

// HitboxBody.atkFlags, HitboxDef.attr.atk.flags
typedef u8 AtkFlags;
#define ATKFLAG_B0 (1 << 0)            // 0x1, 当たった相手に BODY_STATUS_B14 を立て, 攻撃の種類が 4 未満なら atkLayer を (1 << 31) にする
#define ATKFLAG_ENCHANTABLE (1 << 1)   // 0x2, (ゼロ専用) エレメントチップで属性を付与できる, 当たった相手に BODY_STATUS_HIT_BY_ENCHANTABLE を立てる
#define ATKFLAG_BLOCK (1 << 2)         // 0x4, 当たった相手に BODY_STATUS_BLOCKED, 自分に BODY_STATUS_BLOCKING を立てる
#define ATKFLAG_B3 (1 << 3)            // 0x8, 不使用?
#define ATKFLAG_SLASH (1 << 4)         // 0x10, 斬撃属性, 当たった相手に BODY_STATUS_SLASHED を立てる (死体を両断するか)
#define ATKFLAG_RECOIL (1 << 5)        // 0x20, リコイルロッド (チャージ), 当たった相手に BODY_STATUS_RECOILED を立てる
#define ATKFLAG_CANCEL (1 << 6)        // 0x40, 敵の弾 (レモンなど) を消す, サイバーエルフ ELF_ILETHAS を使うとセイバーに付く, 当たった相手に BODY_STATUS_CANCELED, 自分に BODY_STATUS_CANCELING を立てる
#define ATKFLAG_IGNORE_GUARD (1 << 7)  // 0x80, ガード判定を素通りする (Hitbox_OnOverlapAttackGuard が何もしない)

// HitboxBody.atkLayer, HitboxDef.layer.atk, attr.hurtMask, layer.noDamage
// 攻撃の種類を 1 ビットで表し, 喰らい判定の hurtMask, noDamage との AND で当たり方を決める
// bit0..19 は攻撃タイプ 0..3 (ATK_NORMAL, ATK_SABER, ATK_ROD, ATK_SHIELD_BOOMERANG) ごとに 5 ビットずつで, 枠の中の位置を属性で決める, ほかのタイプはこの枠と重なるビットも使う
typedef u32 AtkLayer;
#define ATK_LAYER_BASE(type) ((type) * 5)                                                     // タイプ 0..3 の枠の先頭のビット番号
#define ATK_LAYER(type, element) (1 << (ATK_LAYER_BASE(type) + (element)))                    // タイプ 0..3 で, 属性を付けられない攻撃 (敵の攻撃など)
#define ATK_LAYER_ENCHANTABLE(type, element) (1 << (ATK_LAYER_BASE(type) + ((element) + 1)))  // タイプ 0..3 で, ATKFLAG_ENCHANTABLE の攻撃 (エレメントチップで属性を付けられるゼロの武器), 1 つ隣のビットを使う
#define ATK_LAYER_UNK5 (1 << 2)                                                               // ATK_UNK5
#define ATK_LAYER_BURST_SHOT (1 << 3)                                                         // ATK_BURST_SHOT
#define ATK_LAYER_BLIZZARD_ARROW (1 << 4)                                                     // ATK_BLIZZARD_ARROW
#define ATK_LAYER_UNK8_11(element) (1 << (6 + (element)))                                     // ATK_UNK8..ATK_THROW_BLADE
#define ATK_LAYER_UNK12 (1 << 8)                                                              // ATK_UNK12
#define ATK_LAYER_LASER_SHOT (1 << 16)                                                        // ATK_LASER_SHOT, ATK_UNK14, ATK_UNK15 のうち下の 2 つでない属性のもの
#define ATK_LAYER_UNK14_THUNDER (1 << 17)                                                     // ATK_UNK14 で雷属性
#define ATK_LAYER_UNK15_ICE (1 << 18)                                                         // ATK_UNK15 で氷属性
#define ATK_LAYER_SOUL_LAUNCHER (1 << 21)                                                     // ATK_SOUL_LAUNCHER
#define ATK_LAYER_SOUL_LAUNCHER_FLAME (1 << 22)                                               // ATK_SOUL_LAUNCHER で炎属性
#define ATK_LAYER_B0 (1 << 31)                                                                // タイプ 0..3 で ATKFLAG_B0 の攻撃 (バスターのセミチャージ)

// HitboxBody.invincibleTime
#define INVINCIBLE_TIME_MASK 0x7F   // bit0..6, 残りの無敵時間 (フレーム数)
#define INVINCIBLE_LOCKED (1 << 7)  // 0x80, 立っている間は残り時間に関係なく無敵

typedef struct HitboxDef {
  u8 kind;     // 0x00, see HitboxKind
  u8 faction;  // 0x01, see HitboxFaction
  u8 role;     // 0x02, see HitboxRole
  u8 damage;   // 0x03, 攻撃判定のダメージ, HitboxBody.damage にコピーされる (damage と hitzone が両方 0 の定義は登録されない)
  union {
    struct {           // HITBOX_ATTACK: 攻撃の属性, 攻撃側の HitboxBody にコピーされる
      u8 type;         // 0x04, HitboxAtkType
      u8 element;      // 0x05
      AtkFlags flags;  // 0x06, 攻撃の性質のフラグ, HitboxBody.atkFlags にコピーされる (ATKFLAG_*)
      u8 comboLv;      // 0x07, 連鎖値, 防御側の invincibleLv 以下なら攻撃が通らない
    } atk;
    AtkLayer hurtMask;  // HITBOX_HURT: 攻撃側の HitboxBody.atkLayer と AND を取り, 0 ならこの喰らい判定は処理されない
  } attr;               // 0x04
  u8 hitzone;           // 0x08, 肉質, sDamageScale の行, 0xFF ならダメージを受けない
  u8 hardness;          // 0x09, 特殊なダメージカットなどを実装したい時
  u8 bindFlags;         // 0x0A, see BindFlags
  u8 remaining;         // 0x0B, 当たり判定は複数の HitboxDef で構成される, 配列内でこの後に続く HitboxDef の数, 0 なら登録はここで終わり
  union {
    AtkLayer atk;       // HITBOX_ATTACK: OVERRIDE_LAYER が立っていなければ, 攻撃側の HitboxBody.atkLayer にコピーされる
    AtkLayer noDamage;  // HITBOX_HURT: 攻撃側の HitboxBody.atkLayer と一致すると, ダメージを与えず当たったことだけを伝える (BODY_STATUS_HIT_NO_DAMAGE が立つ), このとき連鎖値の比較も被弾後の無敵もない, スイッチや盾など, 当たっても体力の減らない部位に使う
  } layer;              // 0x0C
  Rect range;           // 0x10, Hitbox の範囲
} HitboxDef;
static_assert(sizeof(HitboxDef) == 24);

struct HitboxBody;

// 基本的に最初の HitboxBody しか使わない (SharksealX_OnHit が 2個目の引数を使っている)
typedef void (*HitboxBodyFunc)(struct HitboxBody*, Coords32*, Coords32*);

typedef struct HitboxBody {
  const struct HitboxDef* hitboxDefs;  // 0x00, 自分の当たり判定を表す HitboxDef の配列, Hitbox_SetDefs で設定する
  const struct HitboxDef* hitDef;      // 0x04, .hitboxDefs のどれかが別の HitboxBody と重なったときの, 自分側の HitboxDef
  Coords32* coord;                     // 0x08, = &Entity.pos
  struct HitboxBody* opponent;         // 0x0C, 重なった相手の HitboxBody (敵とは限らない)
  struct HitboxBody* bindPair;         // 0x10, 拘束技(オメガZXのバインディングボールなど)を食らった時の相手(e.g. Zero ⇆ Binding ball)
  BodyStatus hitStatus;                // 0x14, 今回の重なりで立った BODY_STATUS_*, あとで .status に OR される, onHit はこれが 0 でないときだけ呼ばれる
  BodyStatus status;                   // 0x18
  BodyStatus prevStatus;               // 0x1C
  u8 invincibleTime;                   // 0x20, bit0..6: INVINCIBLE_TIME_MASK (無敵時間, フレーム数), bit7: INVINCIBLE_LOCKED
  u8 bindStrength;                     // 0x21, 拘束を振りほどくのに要る残りの連打量, 拘束技が当たったときに両者に入り, 拘束された側がボタンを連打すると減る
  u8 invincibleLv;                     // 0x22, 無敵レベル(防御側の連鎖値)
  u8 hitAtkType : 4;                   // 0x23.0, 最後に受けた攻撃の HitboxDef.attr.atk.type
  u8 hitElement : 4;                   // 0x23.4, 最後に受けた攻撃の属性, 0: None, 1: Thunder, 2: Flame, 3: Ice
  HitboxBodyFunc onHit;                // 0x24, 攻撃が当たった時 or 食らった時 に呼び出される, HitboxBody_SetOnHit で設定する
  u32 unk_28;                          // 0x28
  Entity* owner;                       // 0x2C, この HitboxBody を持つ Entity
  s16 hp;                              // 0x30
  s16 reachX[2];                       // 0x32, ガード判定に当たった攻撃が届く X の範囲 [最小, 最大], 自分の位置からの相対 (ピクセル単位), ガードの向こうの喰らい判定には当たらない
  u8 overrideFlags;                    // 0x36, 攻撃の値 (damage, element, atkFlags, comboLv) のうち, どれを HitboxDef の値ではなくプログラム側で固定しているかを表すビット, OVERRIDE_*, Hitbox_InitWeaponBody が立てて Hitbox_SetDefs が 0 に戻す
  u8 damage;                           // 0x37, 攻撃のダメージ, HitboxDef.damage がコピーされる
  u8 element;                          // 0x38
  AtkFlags atkFlags;                   // 0x39, 豆をかき消せるなどの攻撃の性質, 当たったときに HitboxDef.attr.atk.flags がコピーされる
  u8 comboLv;                          // 0x3a, 連鎖値(無敵レベル)
  u8 hardness;                         // 0x3b, HitboxDef.hardness と内容は同じ、 (HitboxBody.hardness | HitboxDef.hardness) で処理を行う
  AtkLayer atkLayer;                   // 0x3c, 攻撃側のレイヤ, HitboxDef.layer.atk か attr.atk.type と element から作られ, 喰らい判定の attr.hurtMask, layer.noDamage と照合される
} HitboxBody;                          // 64 bytes
static_assert(sizeof(HitboxBody) == 64);

static inline void HitboxBody_SetOnHit(void* onHit, HitboxBody* body) { body->onHit = onHit; }

// 1 Hitbox が 1 HitboxDef　に対応
typedef struct Hitbox {
  struct Hitbox* next;           // 0x00, Hitboxのリンクリスト (あくまで同じレイヤーのHitbox同士のリンクで、別のHitboxBodyのHitboxも指す)
  const struct HitboxDef* data;  // 0x04, この Hitbox の AABBのデータ (ROM)
  HitboxBody* body;              // 0x08, この Hitbox の持ち主
  Coords32 c;                    // 0x0C, この Hitbox のワールド座標 (= body->coord + data.range)
  u16 w;                         // 0x14, この Hitbox の幅 (= data.range.w)
  u16 h;                         // 0x16, この Hitbox の高さ (= data.range.h)
} Hitbox;                        // 24 bytes
static_assert(sizeof(Hitbox) == 24);

// 0x030032E0
typedef struct HitboxManager {
  u8 disabled;             // 0x000, bitに対応するFACTIONの重なり検知をしない, bit0: FACTION_ALLY, bit1: FACTION_ENEMY, bit2: FACTION_NEUTRAL, bit3..6: Unused, bit7: 全部
  u8 sweep;                // 0x001, bitに対応するFACTIONのEntityを全てkillする, bit0: FACTION_ALLY, bit1: FACTION_ENEMY(Used for area change?), bit2: FACTION_NEUTRAL, bit3..7: Unused
  u8 hitstop;              // 0x002, この値がxxの場合、xxフレーム後まで画面が止まる, セイバーとかの攻撃が当たった時にセット
  u8 length;               // 0x003, 次に追加するコリジョンデータのidxでもある(毎フレーム0にセットされてその後、各エンティティのコリジョンデータが設定されるごとに増えていく)
  Hitbox buf[64];          // 0x004, Hitbox のバッファ
  Hitbox* list[3][3];      // 0x604, Hitbox linklist (.bufのデータのリンクリスト)
  HitboxBody* talkTo;      // 0x628, 会話可能なキャラが会話範囲にいるときにそのキャラのHitboxBodyがセットされる
  HitboxBody* door;        // 0x62C, ドアの当たり判定に入ったときにそのドアのHitboxBodyがセットされる
  HitboxBody* teleportal;  // 0x630, テレポータルの当たり判定に入ったときにそのテレポータルのHitboxBodyがセットされる
} HitboxManager;
static_assert(sizeof(HitboxManager) == 1588);

extern HitboxManager gHitboxManager;

void Hitbox_ResetManager(void);
void Hitbox_ClearAll(void);
void Hitbox_SetDefs(HitboxBody* body, const HitboxDef* defs);
s32 Hitbox_CalcDamage(HitboxBody* a, HitboxBody* d);
void Hitbox_UpdateManager(void);

void Hitbox_AddNonAffine(HitboxBody* body);
void Hitbox_AddFlipable(HitboxBody* body, u8 flip);
void Hitbox_AddRotatable(HitboxBody* body, u8 flip, u8 angle);

void Hitbox_InitWeaponBody(HitboxBody* body, const HitboxDef* defs, s16 damage, s16 element, s16 atkFlags, s16 comboLv);
void Hitbox_InitBody(HitboxBody* body, const HitboxDef* defs, Coords32* coord, s16 hp);

u16 Hitbox_ApplySpikeDamage(HitboxBody* body, u8 damage);

static inline void Hitbox_InitBodyWithOwner(HitboxBody* body, const HitboxDef* defs, s16 hp, void* owner, Coords32* coord) {
  Hitbox_InitBody(body, defs, coord, hp);
  body->owner = owner;
  body->onHit = NULL;
}

#endif  // __INCLUDE_HITBOX_H__
