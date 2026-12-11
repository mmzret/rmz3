#ifndef __INCLUDE_ENTITY_H__
#define __INCLUDE_ENTITY_H__

#include "gba/gba.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "sprite.h"
#include "tile.h"

struct ScriptActor;

#define ENTITY_HDR                                                                                                                                                                                             \
  Entity* prev;              /* 0x00 */                                                                                                                                                                        \
  Entity* next;              /* 0x04 */                                                                                                                                                                        \
  s8 kind;                   /* 0x08, ENTITY_PLAYER or ENTITY_WEAPON, .. */                                                                                                                                    \
  u8 id;                     /* 0x09 */                                                                                                                                                                        \
  u8 flags;                  /* 0x0A, see "include/constants/entity.h"  */                                                                                                                                     \
  u8 flags2;                 /* 0x0B, see "include/constants/entity.h"  */                                                                                                                                     \
  u8 mode[4];                /* 0x0C, u32として1つのモードとして扱うときもある (場合によっては次の処理時のmode[0]をmode[3]に格納しておくなど汎用のバッファとしても使われる)*/                                  \
  u8 work[4];                /* 0x10, general purpose, work[0] と work[1] は Entity の詳細なIDとして使われる(確定?), work[2] は何らかの timer用途　として使われることが多いが、それ以外の用途でも使っている */ \
  void* onUpdate;            /* 0x14, EntityFunc */                                                                                                                                                            \
  struct ScriptActor* actor; /* 0x18, SPAWN コマンド で生成された Entity が持つ */                                                                                                                             \
  u8 uniqueID;               /* 0x1C, Entity生成時に割り当てられる、すべてのEntityを区別するためのID */                                                                                                        \
  u8 invincibleID;           /* 0x1D, 被ダメ時の無敵を表す白塗りをEntityに適用する際にEntityの区別に用いるID */                                                                                                \
  SpriteID spriteID;         /* 0x1E, MotionID の上位バイト, gCharaAnimationsTable または gObjectAnimationsTable の添字 (Chara: 0..162, Object: 0..252) */                                                     \
  u8 texture;                /* 0x1F, sheet/{texture}.png */                                                                                                                                                   \
  u16 tileNum;               /* 0x20 */                                                                                                                                                                        \
  u8 palID;                  /* 0x22, これを変えると色が変わる */                                                                                                                                              \
  u8 savedPalID;             /* 0x23 */                                                                                                                                                                        \
  u8 angle;                  /* 0x24, Entityの回転度合い (描画などで使う) */                                                                                                                                   \
  u8 renderPrio;             /* 0x25, Renderer priority (0..31), lower is rendered first, so higher is rendered above lower */                                                                                 \
  TileAttr physicsAttr;      /* 0x26, flags2 の ENTI_PHYSICS がセットされているときに適用される attr */                                                                                                        \
  Entity* owner;             /* 0x28, 自分を作った側や付いていく相手 (多くは生成時に渡される), 親が GameState のような Entity でない場合もあるので void* にするか検討中 */                                     \
  Entity* link;              /* 0x2C, 自分が作ったものや対になる相手, 狙う相手など, 何を入れるかは Entity による, owner と同じく void* にするか検討中 */

// ここからは Entity によってはこれに従わない使い方をしてるものがあったので分けた (通常のGBAスプライトとして描画するEntityがこのレイアウトと思われる, ほとんどのEntityはこのレイアウト)
#define ENTITY_SPRITE                                                                                                            \
  const Rect* size; /* 0x30 */                                                                                                   \
  Sprite spr;       /* 0x34 USE_COMMON_OAM_RENDERER が　立っていない Entity は　別の構造体としてこの部分のメモリを使っている */  \
  Coords32 pos;     /* 0x54, 座標 */                                                                                             \
  u8 data[16];      /* 0x5C, 使い方は Entity ごとに決める, 前半は VELOCITY, 後半は UNK_COORD で Coords32 として使うことが多い */ \
  AnimState motion; /* 0x6C */

// USE_COMMON_OAM_RENDERER を落として描画を自前でする Entity 向けの ENTITY_SPRITE, 0x34 を Sprite でなく描画タスクとして使う
#define ENTITY_RENDER_TASK                                                                                                       \
  const Rect* size; /* 0x30 */                                                                                                   \
  RenderData task;  /* 0x34, node.fn が描画コールバック, ptr に自分を入れて渡す */                                               \
  Coords32 pos;     /* 0x54, 座標 */                                                                                             \
  u8 data[16];      /* 0x5C, 使い方は Entity ごとに決める, 前半は VELOCITY, 後半は UNK_COORD で Coords32 として使うことが多い */ \
  AnimState motion; /* 0x6C */

struct Entity {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28, USE_COMMON_OAM_RENDERER がセットされている Entity (ほとんどのEntity で使われる)
};  // 116 bytes
static_assert(sizeof(Entity) == 116);

// data の前半, 移動速度 (速度で動かない間はほかの用途にも使う)
#define VELOCITY(p) ((Coords32*)&(p)->data[0])
// data の後半, 用途は Entity ごとに違う (目標や基準の位置が多い)
#define UNK_COORD(p) ((Coords32*)&(p)->data[8])

// Entity + Sprite + HitboxBody
#define HITBOX_ENTITY_HDR     \
  ENTITY_HDR;      /* 0x00 */ \
  ENTITY_SPRITE;   /* 0x28 */ \
  HitboxBody body; /* 0x74 */

struct HitboxEntity {
  HITBOX_ENTITY_HDR;  // 0x00
};  // 180 bytes (0xB4..)
static_assert(sizeof(HitboxEntity) == 180);

// --------------------------------------------

// NOTE:
// 種類ごとの構造体 (Boss, Enemy など) は種類ごとのヘッダ (boss.h, enemy.h など) にある
// buffer のレイアウトが Entity によって違うため, 各 Entity の実装では基本的にそれを使わず各自で定義する (e.g. src/boss/childre.c の Childre)
// buffer を使わないものはそのままでいい

typedef void (*EntityFunc)(Entity*);

extern u8 gEntityIDGenerator;

#endif  // __INCLUDE_ENTITY_H__
