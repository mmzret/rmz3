#include "camera.h"

#include "global.h"
#include "quake.h"
#include "sprite.h"

static void Camera_ChaseTarget(Camera* cam, u8 chaseMode);

void World_GetCameraScrollClamp(Coords32*, Coords32*);

// 0x0801A5BC
void Camera_Reset(Camera* cam, const CameraTemplate* template, Renderer* r) {
  cam->template = template;
  cam->renderer = r;
  cam->pos.x = 0, cam->pos.y = 0;
  ViewCenter_Init(&cam->viewCenter, &cam->pos, 0, 0);
  (cam->viewCenter).offset = &cam->quake;
  cam->chaseMode = 0;
  cam->counter = 0;
  Camera_LoadTemplate(cam, template);
  Camera_ChaseTarget(cam, CHASE_MODE_B3);
}

// 0x0801A5F8
void Camera_Update(Camera* cam) { cam->callback(cam); }

// 0x0801A604
void Camera_Shake(Camera* cam) {
  CalcQuake(&cam->pos, &cam->quake);
  quake_0801acdc(&cam->pos);
}

// 0x0801A620
void Camera_Render(Camera* cam) {
  Renderer* r = cam->renderer;
  if (cam->mode != CM0_DISABLED) {
    Renderer_SetViewCenter(r, &cam->viewCenter);
    Renderer_Flush(r);
  }
}

static void CameraMode0Callback(Camera* _);
static void CameraMode1Callback_ForceScroll(Camera* cam);
static void CameraMode2Callback(Camera* cam);
static void CameraMode3Callback(Camera* cam);
static void CameraMode4Callback(Camera* cam);
static void CameraMode7Callback(Camera* cam);

// 0x0801A640
void Camera_SetMode(Camera* cam, u32 mode) {
  static const CameraFunc sCameraUpdates[8] = {
      [CM0_DISABLED] = CameraMode0Callback,
      [CM1] = CameraMode1Callback_ForceScroll,
      [CM2] = CameraMode2Callback,
      [CM3] = CameraMode3Callback,
      [CM4] = CameraMode4Callback,
      [CM5] = CameraMode4Callback,
      [CM6] = CameraMode4Callback,
      [CM7] = CameraMode7Callback,
  };
  cam->mode = mode;
  *(u32*)&cam->isCallbackOnce = FALSE;
  cam->unk_20 = 0;
  cam->unk_1a = 0;
  cam->callback = sCameraUpdates[mode];
}

// 0x0801A65C
void Camera_LoadTemplate(Camera* cam, const CameraTemplate* t) {
  if (t == NULL) {
    Camera_SetMode(cam, CM0_DISABLED);
    cam->player = NULL;
    cam->chaseMode = 0;
    cam->counter = 0;
    (cam->target).x = 0, (cam->target).y = 0;
    return;
  }

  Camera_SetMode(cam, t->mode);
  cam->chaseMode = t->chaseMode;
  cam->counter = 0;
  cam->player = NULL;
  if (t->mode == CM1) {
    (cam->target).x = (t->target).x;
    (cam->target).y = (t->target).y;
  }
  (cam->forceScrollSpeed).x = (t->forceScrollSpeed).x;
  (cam->forceScrollSpeed).y = (t->forceScrollSpeed).y;
  cam->dx = t->dx, cam->ddx = t->ddx;
  cam->dy = t->dy, cam->ddy = t->ddy;
  cam->boundsX.min = t->boundsX.min;
  cam->boundsX.max = t->boundsX.max;
  cam->boundsY.min = t->boundsY.min;
  cam->boundsY.max = t->boundsY.max;
}

// 0x0801A6D0
// .pos を .target に近づける
static void Camera_ChaseTarget(Camera* cam, u8 chaseMode) {
  switch (chaseMode) {
    case 0: {
      cam->pos.x = (cam->target).x, cam->pos.y = (cam->target).y;
      break;
    }
    default: {
      cam->chaseMode &= ~CHASE_MODE_B3;
      cam->pos.x = (cam->target).x, cam->pos.y = (cam->target).y;
      break;
    }
    case 1: {
      {
        s32 delta = (cam->target).x - cam->pos.x;
        if (delta > 0) {
          cam->pos.x += (delta + 31) >> 5;
        } else {
          cam->pos.x -= (31 - delta) >> 5;
        }
      }
      {
        s32 delta = (cam->target).y - cam->pos.y;
        if (delta > 0) {
          cam->pos.y += (delta + 31) >> 5;
        } else {
          cam->pos.y -= (31 - delta) >> 5;
        }
      }
      break;
    }
    case 2: {
      if (cam->counter < 0x3FF) {
        // カウンタの値でlerp
        s32 t = ++cam->counter;
        {
          s32 x = ((cam->pos.x >> 2) * (0x400 - t)) + (((cam->target).x >> 2) * t);
          if (x < 0) x += 0xFF;
          cam->pos.x = (x >> 8);
        }
        {
          s32 y = ((cam->pos.y >> 2) * (0x400 - t)) + (((cam->target).y >> 2) * t);
          if (y < 0) y += 0xFF;
          cam->pos.y = (y >> 8);
        }
        // 目標値の近くに来たら同じ位置にする(これ以上は計算の無駄)
        if (-128 <= cam->pos.x - (cam->target).x && cam->pos.x - (cam->target).x <= 128) cam->pos.x = (cam->target).x;
        if (-128 <= cam->pos.y - (cam->target).y && cam->pos.y - (cam->target).y <= 128) cam->pos.y = (cam->target).y;
        break;
      }
      cam->pos.x = (cam->target).x, cam->pos.y = (cam->target).y;
      break;
    }
    case 4: {
      if (cam->counter >= 0xFF) {
        cam->pos.x = (cam->target).x, cam->pos.y = (cam->target).y;
        break;
      }
      {
        // カウンタの値でlerp
        s32 t = ++cam->counter;
        {
          s32 x = (cam->pos.x * (0x100 - t)) + ((cam->target).x * t);
          if (x < 0) x += 0xFF;
          cam->pos.x = (x >> 8);
        }
        {
          s32 y = (cam->pos.y * (0x100 - t)) + ((cam->target).y * t);
          if (y < 0) y += 0xFF;
          cam->pos.y = (y >> 8);
        }
        // 目標値の近くに来たら同じ位置にする(これ以上は計算の無駄)
        if (-128 <= cam->pos.x - (cam->target).x && cam->pos.x - (cam->target).x <= 128) cam->pos.x = (cam->target).x;
        if (-128 <= cam->pos.y - (cam->target).y && cam->pos.y - (cam->target).y <= 128) cam->pos.y = (cam->target).y;
      }
      break;
    }
  }
}

/**
 * @retval 0 c is in Camera(= inside screen)
 * @retval カメラからの距離(x方向の距離とy方向の距離の長い方)
 * @note 0x0801A810
 */
u32 Camera_GetDistance(Camera* cam, Coords32* c) {
  s32 dx, dy;

  dx = cam->pos.x - c->x;
  if (dx < 0) {
    dx = -PIXEL(DISPLAY_WIDTH / 2) - dx;
  } else {
    dx = dx - PIXEL(DISPLAY_WIDTH / 2);
  }
  if (dx < 0) dx = 0;

  dy = cam->pos.y - c->y;
  if (dy < 0) {
    dy = -PIXEL(DISPLAY_HEIGHT / 2) - dy;
  } else {
    dy = dy - PIXEL(DISPLAY_HEIGHT / 2);
  }
  if (dy < 0) dy = 0;

  if (dx < dy) {
    return dy;
  }
  return dx;
}

static void CameraMode0Callback(Camera* _) {}

static void CameraMode1Callback_ForceScroll(Camera* cam) {
  if (cam->isCallbackOnce == FALSE) {
    cam->counter = 0;
    cam->isCallbackOnce++;
  }
  (cam->target).x += (cam->forceScrollSpeed).x;
  (cam->target).y += (cam->forceScrollSpeed).y;
  Camera_ChaseTarget(cam, cam->chaseMode);
}

// ゼロのいる位置からカメラを徐々に引き離す
static void CameraMode2Callback(Camera* cam) {
  if (cam->isCallbackOnce == FALSE) {
    cam->counter = 0;
    cam->isCallbackOnce++;
  }
  cam->dx += cam->ddx;
  cam->dy += cam->ddy;
  if (cam->player != NULL) {
    (cam->target).x = (cam->player)->x + cam->dx;
    (cam->target).y = (cam->player)->y + cam->dy;
  }
  Camera_ChaseTarget(cam, cam->chaseMode);
}

// レジスタンスベース、 バイル研究所 の　ボスラッシュ部屋のうち横幅が画面1枚に収まる部屋(ブレイジンフリザード、チルドレイナラビッタ、デスタンツマンティスク、キュービットフォクスター戦) で使用
// 残差は dx (r2) と target.y の読み込み (r1) のレジスタの入れ替えのみ, 一時変数を pos にまとめる, dx/dy をブロック内に分ける, c の構造体コピーは試済
NON_MATCH static void CameraMode3Callback(Camera* cam) {
#ifdef NONMATCHING_C
  Coords32 pos, c, d;
  if (cam->isCallbackOnce == FALSE) {
    cam->counter = 0;
    cam->isCallbackOnce++;
  }
  pos.x = (cam->player)->x + cam->dx;
  pos.y = (cam->player)->y + cam->dy;

  c.x = (cam->target).x;
  c.y = (cam->target).y;

  {
    s32 dx = (cam->target).x - pos.x;
    if (dx > 0) c.x -= dx;
    if (dx < 0) c.x -= dx;
  }
  {
    s32 dy = (cam->target).y - pos.y;
    if (dy > -PIXEL(16)) c.y -= PIXEL(16) + dy;
    if (dy < -PIXEL(24)) c.y -= PIXEL(24) + dy;
  }

  World_GetCameraScrollClamp(&c, &d);
  if (cam->chaseMode & CHASE_MODE_B4) {
    pos.x = c.x;
  } else {
    pos.x = c.x + d.x;
  }
  if (cam->chaseMode & CHASE_MODE_B5) {
    pos.y = c.y;
  } else {
    pos.y = c.y + d.y;
  }

  if (cam->chaseMode & CHASE_MODE_B3) {
    (cam->target).y = pos.y;
    (cam->target).x = pos.x;
  } else {
    // 最大でも動くのは 4px
    if ((cam->target).x + PIXEL(4) < pos.x) {
      (cam->target).x = (cam->target).x + PIXEL(4);
    } else if ((cam->target).x - PIXEL(4) > pos.x) {
      (cam->target).x = (cam->target).x - PIXEL(4);
    } else {
      (cam->target).x = pos.x;
    }

    // 7 : 1 の割合
    if ((cam->target).y - pos.y >= 0) {
      (cam->target).y = ((cam->target).y * 7 + pos.y) >> 3;
    } else {
      (cam->target).y = ((cam->target).y * 7 + pos.y + 7) >> 3;
    }
  }
  Camera_ChaseTarget(cam, cam->chaseMode);
#else
  INCFUNC("asm/func/CameraMode3Callback.inc");
#endif
}

// 0x0801A9E0
// ゼロを追いながら, カメラの中心を left/right/top/bottom の範囲に収める
// 残差は CameraMode3Callback と同じく dx (r2) と target.y の読み込み (r1) のレジスタの入れ替えのみ, dx/dy を c から取る, 関数スコープに出す, 宣言順の入れ替えは試済
NON_MATCH static void CameraMode4Callback(Camera* cam) {
#ifdef NONMATCHING_C
  Coords32 pos, c, d;
  if (cam->isCallbackOnce == FALSE) {
    cam->counter = 0;
    cam->isCallbackOnce++;
  }
  pos.x = (cam->player)->x + cam->dx;
  pos.y = (cam->player)->y + cam->dy;

  c.x = (cam->target).x;
  c.y = (cam->target).y;

  {
    s32 dx = (cam->target).x - pos.x;
    if (dx > 0) c.x -= dx;
    if (dx < 0) c.x -= dx;
  }
  {
    s32 dy = (cam->target).y - pos.y;
    if (dy > -PIXEL(16)) c.y -= PIXEL(16) + dy;
    if (dy < -PIXEL(24)) c.y -= PIXEL(24) + dy;
  }

  World_GetCameraScrollClamp(&c, &d);
  if (cam->chaseMode & CHASE_MODE_B4) {
    pos.x = c.x;
  } else {
    pos.x = c.x + d.x;
  }
  pos.y = c.y + d.y;

  if (pos.x - PIXEL(120) < cam->boundsX.min) pos.x = cam->boundsX.min + PIXEL(120);
  if (pos.x + PIXEL(120) > cam->boundsX.max) pos.x = cam->boundsX.max - PIXEL(120);
  if (pos.y - PIXEL(80) < cam->boundsY.min) pos.y = cam->boundsY.min + PIXEL(80);
  if (pos.y + PIXEL(80) > cam->boundsY.max) pos.y = cam->boundsY.max - PIXEL(80);

  if (cam->chaseMode & CHASE_MODE_B3) {
    (cam->target).y = pos.y;
    (cam->target).x = pos.x;
  } else {
    // 最大でも動くのは 4px
    if ((cam->target).x + PIXEL(4) < pos.x) {
      (cam->target).x = (cam->target).x + PIXEL(4);
    } else if ((cam->target).x - PIXEL(4) > pos.x) {
      (cam->target).x = (cam->target).x - PIXEL(4);
    } else {
      (cam->target).x = pos.x;
    }

    // 7 : 1 の割合
    if ((cam->target).y - pos.y >= 0) {
      (cam->target).y = ((cam->target).y * 7 + pos.y) >> 3;
    } else {
      (cam->target).y = ((cam->target).y * 7 + pos.y + 7) >> 3;
    }
  }
  Camera_ChaseTarget(cam, cam->chaseMode);
#else
  INCFUNC("asm/func/CameraMode4Callback.inc");
#endif
}

static void CameraMode7Callback(Camera* _) {}
