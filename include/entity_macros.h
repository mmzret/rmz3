#ifndef __INCLUDE_ENTITY_MACROS_H__
#define __INCLUDE_ENTITY_MACROS_H__

#include "constants/constants.h"
#include "entity.h"
#include "hitbox.h"

// ここにあるMacroを使わないとコンパイル結果が一致しない
// おそらく元々は static inline だったと思われる

#define INIT_ENTITY_ROUTINE(functable, entity, entityID)                \
  {                                                                     \
    u32 tbl;                                                            \
    EntityFunc** routine_table;                                         \
    tbl = (u32)functable;                                               \
    ((Entity*)entity)->id = entityID;                                   \
                                                                        \
    routine_table = (EntityFunc**)(tbl + (entityID << 2));              \
    ((Entity*)entity)->onUpdate = (void*)(*routine_table)[ENTITY_INIT]; \
  }

// Weapon 以外の Entity を生成するときに必ずこの書き方がされているので、マクロとして定義されてる可能性が高い
#define INIT_RENDER_ENTITY(render_prio, functable, entity, entityID) \
  {                                                                  \
    ((Entity*)entity)->renderPrio = (render_prio);                   \
    INIT_ENTITY_ROUTINE(functable, entity, entityID);                \
    ((Entity*)entity)->tileNum = 0, ((Entity*)entity)->palID = 0;    \
  }

#define INIT_OBJECT_ENTITY(render_prio, functable, entity, entityID) \
  {                                                                  \
    ((Entity*)entity)->renderPrio = (render_prio);                   \
    INIT_ENTITY_ROUTINE(functable, entity, entityID);                \
    ((Entity*)entity)->tileNum = 0, ((Entity*)entity)->palID = 0;    \
    ((Entity*)entity)->flags2 |= WHITE_PAINTABLE;                    \
    ((Entity*)entity)->invincibleID = ((Entity*)entity)->uniqueID;   \
  }

#define SET_ENTITY_ROUTINE(functable, entity, modeID)              \
  {                                                                \
    u32 tbl, id;                                                   \
    EntityFunc** routine_table;                                    \
    tbl = (u32)(functable);                                        \
    id = (((Entity*)entity)->id) << 2;                             \
    routine_table = (EntityFunc**)(tbl + id);                      \
                                                                   \
    *(u32*)(((Entity*)entity)->mode) = modeID;                     \
    ((Entity*)entity)->onUpdate = (void*)(*routine_table)[modeID]; \
  }

// OBJ の横反転 (spr.xflip と spr.oam.xflip) を書く, 式の値は書いた spr.oam.xflip
// Entity の flags には触らない, SET_FACING / SET_FACING_2 の中のほか, OBJ だけを向きに合わせる所でも使う
#define SET_SPRITE_XFLIP(spr, v) ((spr).xflip = (v) & 1, (spr).oam.xflip = (v))

// OBJ の縦反転 (spr.yflip と spr.oam.yflip) を書く, 式の値は書いた spr.oam.yflip
#define SET_SPRITE_YFLIP(spr, v) ((spr).yflip = (v) & 1, (spr).oam.yflip = (v))

// 左右の向きを設定する, dir は DIR_LEFT / DIR_RIGHT (絵は左向きに描かれていて, 右向きは X_FLIP と OBJ の横反転で表す)
// flags を書いてから OBJ を書く, SET_FACING_2 とは書き込む順番だけが違う, 使い分けは docs/memo/xflip-macro-regions.md を参照
#define SET_FACING(enti, dir)                        \
  {                                                  \
    bool8 __dir__ = (dir);                           \
    if (__dir__) {                                   \
      ((Entity*)enti)->flags |= X_FLIP;              \
    } else {                                         \
      ((Entity*)enti)->flags &= ~X_FLIP;             \
    }                                                \
    SET_SPRITE_XFLIP(((Entity*)enti)->spr, __dir__); \
  }

// 上下の反転を設定する, flags を書いてから OBJ を書く, SET_YFLIP_2 との使い分けは docs/memo/xflip-macro-regions.md を参照
#define SET_YFLIP(enti, value)                         \
  {                                                    \
    bool8 __yflip__ = (value);                         \
    if (__yflip__) {                                   \
      ((Entity*)enti)->flags |= Y_FLIP;                \
    } else {                                           \
      ((Entity*)enti)->flags &= ~Y_FLIP;               \
    }                                                  \
    SET_SPRITE_YFLIP(((Entity*)enti)->spr, __yflip__); \
  }

// SET_FACING と同じく左右の向きを設定する, OBJ を書いてから, 書いた値で flags を書く, 使い分けは docs/memo/xflip-macro-regions.md を参照
#define SET_FACING_2(enti, dir)                        \
  {                                                    \
    if (SET_SPRITE_XFLIP(((Entity*)enti)->spr, dir)) { \
      ((Entity*)enti)->flags |= X_FLIP;                \
    } else {                                           \
      ((Entity*)enti)->flags &= ~X_FLIP;               \
    }                                                  \
  }

// OBJ を書いてから, 書いた値で flags を書く, SET_YFLIP との使い分けは docs/memo/xflip-macro-regions.md を参照
#define SET_YFLIP_2(enti, value)                         \
  {                                                      \
    if (SET_SPRITE_YFLIP(((Entity*)enti)->spr, value)) { \
      ((Entity*)enti)->flags |= Y_FLIP;                  \
    } else {                                             \
      ((Entity*)enti)->flags &= ~Y_FLIP;                 \
    }                                                    \
  }

// side (DIR_LEFT / DIR_RIGHT) が enti の後ろ側か, 右を向いていれば右でない側, 左を向いていれば左でない側が後ろ
// 呼び出し側で side を一時変数に受けないと一致しない所がある (docs/memo/is-behind-temp.md)
#define IS_BEHIND(enti, side) ((((Entity*)(enti))->flags & X_FLIP) ? ((side) != DIR_RIGHT) : ((side) != DIR_LEFT))

#define INIT_BODY(obj, defs, hp, onHitHandler)                        \
  {                                                                   \
    ((HitboxEntity*)(obj))->flags |= HAS_HITBOX;                      \
    {                                                                 \
      HitboxBody* body;                                               \
      body = &(((HitboxEntity*)(obj))->body);                         \
      Hitbox_InitBody(body, defs, &((HitboxEntity*)(obj))->pos, hp);  \
      body->owner = (void*)(obj);                                     \
      body->onHit = NULL;                                             \
    }                                                                 \
    HitboxBody_SetOnHit(onHitHandler, &(((HitboxEntity*)obj)->body)); \
  }

// この書き方が非常によく使われるので、マクロとして定義されてる可能性がありそう
#define EXIT_BODY(enti)                               \
  (((HitboxEntity*)(enti))->body).status = 0;         \
  (((HitboxEntity*)(enti))->body).prevStatus = 0;     \
  (((HitboxEntity*)(enti))->body).invincibleTime = 0; \
  ((HitboxEntity*)(enti))->flags &= ~HAS_HITBOX;

#endif  // __INCLUDE_ENTITY_MACROS_H__
