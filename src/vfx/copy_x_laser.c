#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// コピーXのリフレクトレーザーが出す粒 (撃破時の爆発にも使う)

// Entity.work[0]
enum {
  PTCL_TRAIL = 0,  // 飛んでいるレーザーの軌跡 (3フレームごと)
  PTCL_BURST,      // 跳ね返りが3回を超えてレーザーが弾けるときに扇状に飛ぶ破片 (5つ)
  PTCL_EXPLOSION,  // コピーX撃破時の爆発 (CopyX_Death3)
};

static void CopyXLaserPtcl_Init(VFX*);
static void CopyXLaserPtcl_Update(VFX*);
static void CopyXLaserPtcl_Die(VFX*);

const VFXRoutine gCopyXLaserPtclRoutine = {
    [ENTITY_INIT] = (void*)CopyXLaserPtcl_Init,
    [ENTITY_UPDATE] = (void*)CopyXLaserPtcl_Update,
    [ENTITY_DIE] = (void*)CopyXLaserPtcl_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCopyXLaserPtcl(Entity* e, u8 kind, u8 angle) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_COPYX_LASER_PTCL);
    p->owner = (void*)e;
    p->work[0] = kind, p->work[1] = angle;
  }
}

static void CopyXLaserPtcl_InitTrail(VFX*);
static void CopyXLaserPtcl_InitBurst(VFX*);
static void CopyXLaserPtcl_InitExplosion(VFX*);

static void CopyXLaserPtcl_Init(VFX* p) {
  static const VFXFunc sCopyXLaserPtclInits[3] = {
      [PTCL_TRAIL] = CopyXLaserPtcl_InitTrail,
      [PTCL_BURST] = CopyXLaserPtcl_InitBurst,
      [PTCL_EXPLOSION] = CopyXLaserPtcl_InitExplosion,
  };  // 0x0836F22C

  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM096_COPYX_REFLECT_LASER, 1));
  (sCopyXLaserPtclInits[p->work[0]])(p);
}

static void CopyXLaserPtcl_UpdateTrail(VFX*);
static void CopyXLaserPtcl_UpdateBurst(VFX*);
static void CopyXLaserPtcl_UpdateExplosion(VFX*);

static void CopyXLaserPtcl_Update(VFX* p) {
  static const VFXFunc sCopyXLaserPtclUpdates[3] = {
      [PTCL_TRAIL] = CopyXLaserPtcl_UpdateTrail,
      [PTCL_BURST] = CopyXLaserPtcl_UpdateBurst,
      [PTCL_EXPLOSION] = CopyXLaserPtcl_UpdateExplosion,
  };  // 0x0836F238
  (sCopyXLaserPtclUpdates[p->work[0]])(p);
}

static void CopyXLaserPtcl_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void CopyXLaserPtcl_InitTrail(VFX* p) {
  Entity* laser = p->owner;
  SET_FACING(p, FALSE);
  p->renderPrio = 9;
  p->pos = laser->pos;
  p->work[2] = 0;
  CopyXLaserPtcl_Update(p);
}

// work[1] の向きへ乱数の速さで飛ばし, work[3] * 7 フレームで止まる減速量を unk_coord に入れる
static void CopyXLaserPtcl_InitBurst(VFX* p) {
  Entity* laser = p->owner;
  s32 speed;
  SET_FACING(p, FALSE);
  p->pos = laser->pos;
  p->work[3] = RANDOM(gRng) % 3 + 3;
  p->work[2] = 0;
  speed = (RANDOM(gRng) & 0xFF) + 256;
  VELOCITY(p)->x = Q8_MUL_FLOOR(speed, COS(p->work[1]));
  VELOCITY(p)->y = Q8_MUL_FLOOR(speed, SIN(p->work[1]));
  UNK_COORD(p)->x = VELOCITY(p)->x / (p->work[3] * 7);
  UNK_COORD(p)->y = VELOCITY(p)->y / (p->work[3] * 7);
  CopyXLaserPtcl_Update(p);
}

// コピーXの 20 ピクセル上から work[1] の向きへ乱数の速さで飛ばし, work[3] * 7 フレームで止まる減速量を unk_coord に入れる
static void CopyXLaserPtcl_InitExplosion(VFX* p) {
  Entity* copyx = p->owner;
  s32 speed;
  SET_FACING(p, FALSE);
  p->pos = copyx->pos;
  p->pos.y -= PIXEL(20);
  p->work[3] = RANDOM(gRng) % 3 + 3;
  p->work[2] = 0;
  speed = (RANDOM(gRng) & 0x1FF) + 768;
  VELOCITY(p)->x = Q8_MUL_FLOOR(speed, COS(p->work[1]));
  VELOCITY(p)->y = Q8_MUL_FLOOR(speed, SIN(p->work[1]));
  UNK_COORD(p)->x = VELOCITY(p)->x / (p->work[3] * 7);
  UNK_COORD(p)->y = VELOCITY(p)->y / (p->work[3] * 7);
  CopyXLaserPtcl_Update(p);
}

static void CopyXLaserPtcl_UpdateTrail(VFX* p) {
  if (p->work[2] == 0) {
    UpdateSpriteAnimation(p);
    p->work[2] = 3;
  } else {
    p->work[2]--;
  }
  if (IsSpriteAnimEnd(p)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CopyXLaserPtcl_Die(p);
  }
}

// unk_coord ずつ減速しながら飛び, アニメは work[3] フレームおきに進めて終わったら消える
static void CopyXLaserPtcl_UpdateBurst(VFX* p) {
  if (p->work[2] == 0) {
    UpdateSpriteAnimation(p);
    p->work[2] = p->work[3];
  } else {
    p->work[2]--;
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->x -= UNK_COORD(p)->x;
  VELOCITY(p)->y -= UNK_COORD(p)->y;
  if (IsSpriteAnimEnd(p)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CopyXLaserPtcl_Die(p);
  }
}

// unk_coord ずつ減速しながら飛び, アニメは work[3] フレームおきに進めて終わったら消える
static void CopyXLaserPtcl_UpdateExplosion(VFX* p) {
  if (p->work[2] == 0) {
    UpdateSpriteAnimation(p);
    p->work[2] = p->work[3];
  } else {
    p->work[2]--;
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->x -= UNK_COORD(p)->x;
  VELOCITY(p)->y -= UNK_COORD(p)->y;
  if (IsSpriteAnimEnd(p)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    CopyXLaserPtcl_Die(p);
  }
}
