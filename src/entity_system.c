#include "entity_system.h"

#include "entity.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "renderer.h"
#include "sprite.h"
#include "world.h"

struct Player;

// ResetEntityEnvironment でリセットしてるので塊？ (オフセットではなく、個別のアドレスでそれぞれアクセスしているので構造体ではなさそうだ)
COMMON_DATA bool8 gIsPlayDamageSE = FALSE;  // 0x0202F330
COMMON_DATA s32 s32_0202f334 = 0;
COMMON_DATA bool8 gInTransport = FALSE;        // オペレータによる転送 or ファントムトランスポータルによる転送中
COMMON_DATA ALIGNED(4) u16 gTimeElfTimer = 0;  // ストパーラ系の効果持続時間の残り
COMMON_DATA struct Player* pZero2 = NULL;
COMMON_DATA bool8 gInHitStopFrames = FALSE;  // 030032e2 のコピー
COMMON_DATA ALIGNED(4) u8 gInChat = 0;       // NPCと会話中に立つフラグ? (会話中にここを0にするとメッセージウィンドウは消えないがゼロを自由に動かせるようになった, 080232c8 と関連)
COMMON_DATA ALIGNED(4) u8 gEntityIDGenerator = 0;
COMMON_DATA ALIGNED(4) bool8 gPause = 0;          // これがtrueのとき画面がpause状態(回復中のような状態)になる
COMMON_DATA ALIGNED(4) u8 gMatrixCount = 0;       // Affine変換を行うオブジェクトの数
COMMON_DATA ALIGNED(4) bool8 gIsUsingDoor3D = 0;  // 画面が暗転してる時にtrue?
COMMON_DATA u32 gECrystalGainAmount = 0;
COMMON_DATA u32 gWhitePaintFlags[8] = {};
COMMON_DATA u32 gLifeRecoverAmount = 0;  // n > 0のときゼロの体力がn回復する
COMMON_DATA u32* gFieldFramePtr = NULL;  // -> &g->fieldFrame;
COMMON_DATA u32 gRng = 0;
COMMON_DATA u32 gSubtankRecoverAmount = 0;  // n > 0 のときサブタンクが n/4だけ回復

// 0x08016DB4
void ResetEntityEnvironment(void) {
  InitSpriteVramBases();
  gEntityIDGenerator = 0;
  gInHitStopFrames = FALSE;
  gIsPlayDamageSE = FALSE;
  gLifeRecoverAmount = 0;
  gSubtankRecoverAmount = 0;
  gECrystalGainAmount = 0;
  gInChat = 0;
  gIsUsingDoor3D = FALSE;
  gInTransport = FALSE;
  gPause = FALSE;
  gTimeElfTimer = 0;
}

/**
 * @brief 引数の EntityHeader の示す fnを処理していく
 * @note 0x08016E1C
 */
void UpdateEntities(EntityHeader* h) {
  Entity* p = StartEntityListIteration(h);
  while (p != ((void*)&h->tail)) {
    ((EntityFunc)p->onUpdate)(p);
    p = GetNextEntity(h);
  }
}

void UpdateColliderEntities(EntityHeader* h) {
  Entity* p = StartEntityListIteration(h);
  while (p != (Entity*)&h->tail) {
    ((EntityFunc)p->onUpdate)(p);
    if (p->flags2 & ENTI_PHYSICS) {
      Collider_Add(p->uniqueID, p->physicsAttr, &p->pos, p->size);
    }
    p = GetNextEntity(h);
  }
}

// EntityHeaderの全部のEntityのHitboxデータを HitboxManager に登録
void RegisterHitboxes(EntityHeader* h) {
  HitboxEntity* p = (void*)StartEntityListIteration(h);

  while (p != (HitboxEntity*)&h->tail) {
    if (p->flags & HAS_HITBOX) {
      HitboxBody* body = &p->body;
      if (p->flags & FLIPABLE) {
        if (p->flags & AFFINE) {
          Hitbox_AddRotatable(body, (p->flags & 0x30) >> 4, p->angle);
        } else {
          Hitbox_AddFlipable(body, (p->flags & 0x30) >> 4);
        }
      } else {
        Hitbox_AddNonAffine(body);
      }
    }
    p = (HitboxEntity*)GetNextEntity(h);
  }
}

/**
 * @brief 各EntityHeaderの持つEntityを見ていって、必要な場合は 無敵点滅処理 と ダメージSE を行う
 * @note 0x08016EF4
 */
// 残差は 78/78 命令で 1 か所, ダメージ音の判定の status を原典は p+0x8C から読み直す (こちらは body 基準で body+0x18), body を取らずに p->body.status と書くと 1 回目の判定のアドレスが使い回されて 83 命令になる
// Tier A は試済 (body を全体で取る, 条件を && 1 つに, (&p->body)->status, faction だけ p から読む), 未: 1 回目と 2 回目の status の読み出しを gcse に別の式と見せる自然な形, Tier C
// p->body.status を 2 回書くと, 1 回目の p+0x8C を r5 に写して 2 回目で使い回す (83 命令), body を if の頭で取って 1 回目もそこから読むと 74 命令, 2026-12-07 に faction だけ p から読む形を測り直したが今と同じ
NON_MATCH void RunDamageEffect(EntityHeader* h) {
#ifdef NONMATCHING_C
  HitboxEntity* p = (void*)StartEntityListIteration(h);

  while (p != (HitboxEntity*)&h->tail) {
    if ((p->flags & HAS_HITBOX) && (p->flags2 & WHITE_PAINTABLE)) {
      if ((p->body.status & BODY_STATUS_WHITE) || (p->body.prevStatus & BODY_STATUS_WHITE) || (p->body.invincibleTime & 2)) {
        gWhitePaintFlags[p->invincibleID >> 5] |= 1 << (p->invincibleID & 0x1F);
      }
      if (!gInHitStopFrames) {
        HitboxBody* body = &p->body;
        if ((body->status & BODY_STATUS_WHITE) && (body->hitboxDefs->faction != FACTION_ALLY)) {
          gIsPlayDamageSE = TRUE;
        }
      }
    }
    p = (HitboxEntity*)GetNextEntity(h);
  }
#else
  INCFUNC("asm/func/RunDamageEffect.inc");
#endif
}

void DrawEntity(EntityHeader* h, Renderer* r) {
  Entity* p = StartEntityListIteration(h);

  while (p != ((void*)&h->tail)) {
    if (p->flags & DISPLAY) {
      Sprite* spr = &p->spr;

      if (p->flags & AFFINE) {
        (spr->oam).matrixNum = gMatrixCount;
        if (gMatrixCount < 31) gMatrixCount++;

        if (p->flags2 & SCALEROT) {
          if (p->flags2 & ENTITY_FLAG2_B1) {
            Sprite_ScaleRotate(spr, p->angle);
          } else {
            Sprite_ScaleRotateNoProto(spr, p->angle);
          }
        } else {
          Sprite_Rotate(spr, p->angle);
        }
      }
      if (p->flags & USE_COMMON_OAM_RENDERER) {
        Renderer_SendTask(r, (void*)spr, (spr->oam).priority, p->renderPrio);  // normal rendering (as GBA sprites)
      } else {
        Renderer_SendTask(r, (void*)spr, 0, p->renderPrio);  // custom rendering
      }
    }
    p = GetNextEntity(h);
  }
}

// gWhitePaintFlags を見て白塗りにするか以外は DrawEntity と同じ
void DrawCollidableEntity(EntityHeader* h, Renderer* r) {
  Entity* p = StartEntityListIteration(h);

  while (p != ((void*)&h->tail)) {
    if (p->flags & DISPLAY) {
      Sprite* spr = &p->spr;

      if (p->flags & USE_COMMON_OAM_RENDERER) {
        if (gWhitePaintFlags[p->invincibleID >> 5] & (1 << (p->invincibleID & 0x1F))) {
          (spr->oam).paletteNum = 13;
        } else {
          (spr->oam).paletteNum = p->savedPalID;
        }

        if (p->flags & AFFINE) {
          (spr->oam).matrixNum = gMatrixCount;
          if (gMatrixCount < 31) gMatrixCount++;

          if (p->flags2 & SCALEROT) {
            if (p->flags2 & ENTITY_FLAG2_B1) {
              Sprite_ScaleRotate(spr, p->angle);
            } else {
              Sprite_ScaleRotateNoProto(spr, p->angle);
            }
          } else {
            Sprite_Rotate(spr, p->angle);
          }
        }
        Renderer_SendTask(r, (void*)spr, (spr->oam).priority, p->renderPrio);  // normal rendering (as GBA sprites)
      } else {
        Renderer_SendTask(r, (void*)spr, 0, p->renderPrio);  // custom rendering
      }
    }
    p = GetNextEntity(h);
  }
}

Entity* GetNearestEntity(EntityHeader* h, Coords32* c) {
  Entity* p;
  Entity* result = NULL;
  u32 min = 0xFFFFFFFF;
  if (h->length == h->remaining) {
    return result;
  }

  p = GetEntityList(h);
  while (p != (Entity*)&h->tail) {
    if ((p->flags & DISPLAY) && (p->flags & HAS_HITBOX)) {
      s32 x = (p->pos.x - c->x) >> 8;
      s32 y = (p->pos.y - c->y) >> 8;
      u32 d = (x * x) + (y * y);
      if (d < min) {
        min = d;
        result = p;
      }
    }
    p = GetNextEntity(h);
  }
  return result;
}

u16 countSpecificEntities1(EntityHeader* h, u8 id) {
  Entity* p;
  Entity* saved;
  u16 val = 0;
  if (h->length == h->remaining) return 0;

  saved = h->cur;
  p = GetEntityList(h);
  while (p != (Entity*)&h->tail) {
    if (p->id == id) val++;
    p = GetNextEntity(h);
  }
  h->cur = saved;
  return val;
}

u16 countSpecificEntities2(EntityHeader* h, u8 id, u8 r2, u8 r3) {
  Entity* p;
  Entity* saved;
  u16 val = 0;
  if (h->length == h->remaining) return 0;

  saved = h->cur;
  p = GetEntityList(h);
  while (p != (Entity*)&h->tail) {
    if (((p->id == id) && (p->work[0] == r2)) && (p->work[1] == r3)) val++;
    p = GetNextEntity(h);
  }
  h->cur = saved;
  return val;
}
