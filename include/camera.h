#ifndef __INCLUDE_CAMERA_H__
#define __INCLUDE_CAMERA_H__

#include "gba/gba.h"
#include "renderer.h"
#include "types.h"

struct Renderer;
typedef struct Camera Camera;

typedef void (*CameraFunc)(Camera*);

// CameraTemplate.mode, Camera.mode
typedef enum {
  CM0_DISABLED = 0,
  CM1 = 1,
  CM2 = 2,
  CM3 = 3,
  CM4 = 4,
  CM5 = 5,
  CM6 = 6,
  CM7 = 7,
} CameraMode;

// chaseMode
#define CHASE_MODE_B0 (1 << 0)
#define CHASE_MODE_B1 (1 << 1)
#define CHASE_MODE_B2 (1 << 2)
#define CHASE_MODE_B3 (1 << 3)
#define CHASE_MODE_B4 (1 << 4)
#define CHASE_MODE_B5 (1 << 5)

// カメラの初期設定
typedef struct CameraTemplate {
  u8 mode;                    // 0x00, -> Camera.mode
  u8 chaseMode;               // 0x01, -> Camera.chaseMode
  u8 targetIdx;               // 0x02, カメラが追う VM.actors の番号 (mode が CM1 以外のとき)
  u8 _;                       // 0x03, padding
  Coords32 target;            // 0x04, -> Camera.target (mode が CM1 のとき)
  Coords32 forceScrollSpeed;  // 0x0C
  s16 dx;                     // 0x14
  s16 ddx;                    // 0x16
  s16 dy;                     // 0x18
  s16 ddy;                    // 0x1A
  Range boundsX;              // 0x1C, -> Camera.boundsX
  Range boundsY;              // 0x24, -> Camera.boundsY
} CameraTemplate;             // 44 bytes
static_assert(sizeof(CameraTemplate) == 44);

struct Camera {
  ViewCenter viewCenter;           // 0x00, Renderer に渡す画面の中心, pos と quake を指す
  const CameraTemplate* template;  // 0x0C
  struct Renderer* renderer;       // 0x10
  CameraFunc callback;             // 0x14, 毎フレーム呼び出される
  s8 mode;                         // 0x18
  u8 chaseMode;                    // 0x19, .target に .pos を近づける挙動モード
  s16 unk_1a;                      // 0x1A
  bool8 isCallbackOnce;            // 0x1C, .mode が変わったら FALSE になって、 .callback が呼び出されると TRUE になるフラグ
  u16 ALIGNED(4) unk_20;           // 0x20
  s16 counter;                     // 0x22, Lerp用のフレームカウンタ
  u8 unk_24[4];                    // 0x24
  Coords32 quake;                  // 0x28, 画面の振動
  Coords32 target;                 // 0x30, .posがあるべき位置 .flagsによって、ここに .pos を徐々に近づけたり、一気にここに.coordがワープするよう設定する
  Coords32 pos;                    // 0x38, カメラの位置, 画面の中央の座標
  Coords32 forceScrollSpeed;       // 0x40, 強制スクロールの速度
  Coords32* player;                // 0x48, プレイヤーの座標
  s32 dx;                          // 0x4C
  s32 ddx;                         // 0x50
  s32 dy;                          // 0x54
  s32 ddy;                         // 0x58
  Range boundsX;                   // 0x5C, cameraMode 4以上のときにカメラが動ける横の範囲 (左端と右端)
  Range boundsY;                   // 0x64, 縦の範囲 (上端と下端)
};
static_assert(sizeof(Camera) == 108);

void Camera_Reset(Camera* cam, const CameraTemplate* template, struct Renderer* r);
void Camera_Update(Camera* cam);
void Camera_Render(Camera* cam);
void Camera_Shake(Camera* cam);
void Camera_SetMode(Camera* cam, u32 mode);
void Camera_LoadTemplate(Camera* cam, const CameraTemplate* t);
u32 Camera_GetDistance(Camera* cam, Coords32* c);

#endif  // __INCLUDE_CAMERA_H__
