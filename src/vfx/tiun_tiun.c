#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "trig.h"
#include "vfx.h"

// ゼロ死亡時のティウンティウン (光の玉が 2 回に分けて広がる)

typedef struct TiunTiun {
  ENTITY_HDR;       // 0x00
  ENTITY_SPRITE;    // 0x28
  Coords32 origin;  // 0x74, 2 回目を出す位置
  u8 unk_7c[8];     // 0x7C
} TiunTiun;
static_assert(sizeof(TiunTiun) == sizeof(VFX));

typedef void (*TiunTiunFunc)(TiunTiun*);

static void TiunTiun_Init(TiunTiun*);
static void TiunTiun_Update(TiunTiun*);
static void TiunTiun_Die(TiunTiun*);

const VFXRoutine gTiunTiunRoutine = {
    [ENTITY_INIT] = (void*)TiunTiun_Init,
    [ENTITY_UPDATE] = (void*)TiunTiun_Update,
    [ENTITY_DIE] = (void*)TiunTiun_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 8 方向へ光の玉を飛ばす, repeat なら 1 つ目の玉が出た位置を覚えておき, 少し遅い 2 回目を出す
// 残差は work[1] に入れる値を r0 から r1 へ写す 1 命令だけ (命令数 94 対 95)
// Tier A-C は試済 (三項演算子と & の書き分け, 値を変数に受ける, 速さを式の中に書く, xor だけ変数に受ける, work[1] に入れてから if (p->work[1]) で見る)
// 原典は (i == 0) & repeat の分岐の合流で r0 の値を r1 に写してから書き込みと比較に使う
NON_MATCH void CreateTiunTiun(s32 x, s32 y, bool8 repeat) {
#ifdef NONMATCHING_C
  s32 i;
  for (i = 0; i < 8; i++) {
    TiunTiun* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      bool8 again, slow;
      INIT_VFX_ROUTINE(p, VFX_TIUN_TIUN);
      p->work[0] = 0;
      again = (i == 0) & repeat;
      p->work[1] = again;
      if (again) {
        (p->origin).x = x, (p->origin).y = y;
      }
      slow = repeat ^ 1;
      VELOCITY(p)->x = Q8_MUL(COS(i * 32), PIXEL(2) - slow * PIXEL(0.25));
      VELOCITY(p)->y = Q8_MUL(SIN(i * 32), PIXEL(2) - slow * PIXEL(0.25));
      p->pos.x = x, p->pos.y = y;
    }
  }
#else
  INCFUNC("asm/func/CreateTiunTiun.inc");
#endif
}

static void TiunTiun_InitOrb(TiunTiun*);

static void TiunTiun_Init(TiunTiun* p) {
  static const TiunTiunFunc sTiunTiunInits[1] = {
      TiunTiun_InitOrb,
  };
  (sTiunTiunInits[p->work[0]])(p);
}

static void TiunTiun_UpdateOrb(TiunTiun*);

static void TiunTiun_Update(TiunTiun* p) {
  static const TiunTiunFunc sTiunTiunUpdates[1] = {
      TiunTiun_UpdateOrb,
  };
  (sTiunTiunUpdates[p->work[0]])(p);
}

static void TiunTiun_Die(TiunTiun* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 0x080B3698
static void TiunTiun_InitOrb(TiunTiun* p) {
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->spr.oam.priority = 0;
  p->work[3] = 0x80;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  TiunTiun_Update(p);
}

// 光の玉のアニメを繰り返しながら飛んで 128 フレームで消える, 2 回目を出す玉は 20 フレーム目にそれを出す
static void TiunTiun_UpdateOrb(TiunTiun* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM235_TIUN_TIUN, 0));
      p->flags |= DISPLAY;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      p->work[2] = 2;
      p->flags &= ~DISPLAY;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 0;
      }
      break;
    }
  }
  if (p->work[1] && p->work[3] == 108) {
    CreateTiunTiun((p->origin).x, (p->origin).y, FALSE);
  }
  if (--p->work[3] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}
